#!/bin/bash
#
# Builds a single package. Used by CI, works locally as well:
#
#   build-package.sh <deb|rpm|arch> <rdhm-agent|rdhm-monitor> [output directory]
#
# Version and changelog are filled in a temporary copy of the sources, based on
# CMakeLists.txt and packaging/release-notes. The checkout is never modified.
#
# BUILD_NUMBER environment variable:
#   release   build the exact project version
#   <number>  build a development package, older than the project version
#   unset     as above, with the count of commits as the number
#
set -euo pipefail

if [ $# -lt 2 ]; then
    sed -n '3,/^set/{/^#/s/^# \{0,1\}//p}' "$0" >&2
    exit 1
fi

format="$1"
component="$2"
output_dir="${3:-$PWD}"

root="$(cd "$(dirname "$0")/../.." && pwd)"
packaging="$root/packaging"
notes_dir="$packaging/release-notes"
maintainer='Michał Walenciak <michalwalenciak@gmail.com>'

version="$("$packaging/internal/version.sh")"
build_number="${BUILD_NUMBER:-$(git -C "$root" rev-list --count HEAD)}"

# '~' sorts before the end of a version in deb and rpm. Pacman does not support it, but
# sorts a letter suffix the same way.
if [ "$build_number" != release ]; then
    case "$format" in
        arch) version="${version}dev${build_number}" ;;
        *)    version="${version}~dev${build_number}" ;;
    esac
fi

# Calls "$1 <version> <date> <notes file>" for each version, the newest first.
for_each_version() {
    local file

    if [ "$build_number" != release ]; then
        "$1" "$version" "$(date -u +%F)" "$notes_dir/next.md"
    fi

    for file in $(cd "$notes_dir" && ls | grep -E '^[0-9]+\.[0-9]+\.[0-9]+\.md$' | sort -rV); do
        "$1" "${file%.md}" "$(sed -n '1s/^# .* - //p' "$notes_dir/$file")" "$notes_dir/$file"
    done
}

# Prints changes from notes file $1, each prefixed with $2.
print_changes() {
    local changes
    changes="$(sed -n 's/^- //p' "$1")"
    sed "s/^/$2/" <<< "${changes:-Development build.}"
}

deb_changelog_entry() {
    printf '%s (%s-1) unstable; urgency=medium\n\n' "$component" "$1"
    print_changes "$3" '  * '
    printf '\n -- %s  %s\n\n' "$maintainer" "$(LC_ALL=C date -u -d "$2" '+%a, %d %b %Y %H:%M:%S +0000')"
}

rpm_changelog_entry() {
    printf '* %s %s - %s-1\n' "$(LC_ALL=C date -u -d "$2" '+%a %b %d %Y')" "$maintainer" "$1"
    print_changes "$3" '- ' | sed 's/%/%%/g'
    echo
}

fill_version() {
    sed "s/@VERSION@/$version/" "$1"
}

mkdir -p "$output_dir"
output_dir="$(cd "$output_dir" && pwd)"

work_dir="$(mktemp -d)"
trap 'rm -rf "$work_dir"' EXIT

source_name="$component-$version"
source_dir="$work_dir/$source_name"
mkdir "$source_dir"
tar -C "$root" -c --exclude=.git --exclude='./build*' . | tar -C "$source_dir" -x

echo "Building $format package: $source_name"

case "$format" in
    deb)
        cp -r "$packaging/deb/$component/debian" "$source_dir/debian"
        for_each_version deb_changelog_entry > "$source_dir/debian/changelog"

        (cd "$source_dir" && dpkg-buildpackage -b -us -uc)
        cp "$work_dir"/*.deb "$output_dir/"
        ;;

    rpm)
        mkdir "$work_dir"/{BUILD,RPMS,SOURCES,SPECS,SRPMS}
        tar -C "$work_dir" -czf "$work_dir/SOURCES/$source_name.tar.gz" "$source_name"

        spec="$work_dir/SPECS/$component.spec"
        fill_version "$packaging/rpm/$component.spec" > "$spec"
        for_each_version rpm_changelog_entry >> "$spec"

        rpmbuild -bb --define "_topdir $work_dir" "$spec"
        find "$work_dir/RPMS" -name '*.rpm' -exec cp {} "$output_dir/" \;
        ;;

    arch)
        mkdir "$work_dir/arch"
        tar -C "$work_dir" -czf "$work_dir/arch/$source_name.tar.gz" "$source_name"

        cp "$packaging/arch/$component"/* "$work_dir/arch/"
        fill_version "$packaging/arch/$component/PKGBUILD" > "$work_dir/arch/PKGBUILD"

        cd "$work_dir/arch"
        # Missing dependencies are installed on CI only
        PKGDEST="$output_dir" makepkg --force --skipchecksums ${CI:+--syncdeps --noconfirm}
        ;;

    *)
        echo "Unknown package format: $format" >&2
        exit 1
        ;;
esac

ls -lh "$output_dir"
