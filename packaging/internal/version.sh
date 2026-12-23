#!/bin/bash
#
# The project version is stored only in the root CMakeLists.txt.
#
#   version.sh          print the version
#   version.sh --next   print the next minor version
#   version.sh X.Y.Z    set the version
#
set -euo pipefail

cmakelists="$(cd "$(dirname "$0")/../.." && pwd)/CMakeLists.txt"
version="$(sed -n 's/^project(.* VERSION \([0-9]*\.[0-9]*\.[0-9]*\)).*/\1/p' "$cmakelists")"

if [ -z "$version" ]; then
    echo "Could not find project version in $cmakelists" >&2
    exit 1
fi

case "${1:-}" in
    '')
        echo "$version"
        ;;
    --next)
        IFS=. read -r major minor _ <<< "$version"
        echo "$major.$((minor + 1)).0"
        ;;
    *)
        if [[ ! "$1" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
            echo "Version must use X.Y.Z format, got: $1" >&2
            exit 1
        fi
        sed -i "s/^\(project(.* VERSION \)$version)/\1$1)/" "$cmakelists"
        ;;
esac
