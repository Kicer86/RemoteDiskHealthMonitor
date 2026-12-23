#!/bin/bash
#
# Prepares a release and opens a pull request with it:
#
#   packaging/release.sh X.Y.Z [base branch]
#
# Changes are taken from packaging/release-notes/next.md. Everything is done in
# a temporary checkout of the base branch (master by default) from GitHub, so
# your working tree is not touched. The rest happens on CI once the pull request
# is merged, see packaging/README.md.
#
set -euo pipefail

fail() {
    echo "$*" >&2
    exit 1
}

version="${1:-}"
base="${2:-master}"

[[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || fail "Usage: packaging/release.sh X.Y.Z [base branch]"
command -v gh > /dev/null || fail "GitHub CLI (gh) is required to open a pull request"

cd "$(dirname "$0")/.."

branch="release-$version"

git fetch --quiet --no-recurse-submodules origin "$base"
base_commit="$(git rev-parse FETCH_HEAD)"

[ -z "$(git ls-remote origin "refs/tags/v$version")" ] || fail "Version $version is already released"
[ -z "$(git ls-remote origin "refs/heads/$branch")" ] || fail "Branch $branch already exists on GitHub"

checkout="$(mktemp -d)"
trap 'git worktree remove --force "$checkout"' EXIT
git worktree add --quiet --detach "$checkout" "$base_commit"

(
    cd "$checkout"

    next=packaging/release-notes/next.md
    notes="packaging/release-notes/$version.md"

    grep -q '^- ' "$next" || fail "$next on $base lists no changes"
    ! grep -nvE '^(- .*)?$' "$next" || fail "Each line of $next must start with '- '"
    [ ! -e "$notes" ] || fail "$notes already exists on $base"

    { printf '# %s - %s\n\n' "$version" "$(date -u +%F)"; cat "$next"; } > "$notes"
    : > "$next"
    packaging/internal/version.sh "$version"

    git add packaging/release-notes CMakeLists.txt
    git commit --quiet -m "Release $version"
    git --no-pager show --stat --format='%s%n' HEAD
    cat "$notes"

    echo
    read -r -p "Push it and open a pull request to $base? [y/N] " answer
    [[ "$answer" =~ ^[yY]$ ]] || fail "Cancelled, nothing was pushed"

    git push --quiet origin "HEAD:refs/heads/$branch"
    # gh cannot choose the repository on its own when there are more remotes
    gh pr create --repo "$(git remote get-url origin)" --base "$base" --head "$branch" --title "Release $version" --body-file "$notes"
)
