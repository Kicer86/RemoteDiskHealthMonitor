# Packaging Release Workflow

Use `bump-version.cmake` when preparing a release. It updates the CMake project
version, synchronizes package metadata, and writes Debian/RPM changelog entries with
the current UTC date.

Create a short release notes file with one important change per line:

```text
- Add SMART vendor profile support.
- Fix Linux disk capacity parsing for NVMe devices.
```

Then run:

```sh
cmake -DNEW_VERSION=0.4.0 -DCHANGELOG_FILE=packaging/release-notes/0.4.0.md -P packaging/bump-version.cmake
```

For verification-only CI checks, keep using:

```sh
cmake -DVERIFY_ONLY=ON -P packaging/sync-package-version.cmake
```

Add `-DREQUIRE_CHANGELOG=ON` to also require changelog entries for the current version.
CI does it for release tags only.

## Development builds

Between releases the project version is the version being worked on, and changelogs have
no entry for it yet. CI marks packages built without a release tag as older than that
version, for example `0.4.0~dev123` (`0.4.0dev123` for pacman), where the number is the
count of commits:

```sh
cmake -DDEV_NUMBER="$(git rev-list --count HEAD)" -P packaging/set-dev-version.cmake
```

The script modifies packaging files in place, do not commit its results. Run it before
building a Debian package locally, otherwise the package gets the version of the last
changelog entry.
