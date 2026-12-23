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
