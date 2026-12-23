# Packaging and releases

## Day to day

Describe changes visible to users in [release-notes/next.md](release-notes/next.md), one per
line, each line starting with `- `:

```text
- Add SMART vendor profile support.
- Fix Linux disk capacity parsing for NVMe devices.
```

The same notes go to the Debian and RPM changelogs of both packages, and to the GitHub
release.

## Making a release

1. Run the script. It needs `git` and a logged in [GitHub CLI](https://cli.github.com)
   (`gh`):

   ```sh
   packaging/release.sh 0.3.0
   ```

   It works on a temporary checkout of `master` from GitHub, so only merged changes are
   released and your working tree stays untouched. It moves notes from `next.md` to
   `0.3.0.md`, sets the version, shows the result and, once confirmed, opens a pull request.

2. Merge the pull request. CI builds the packages, and when all of them succeed it:
   - tags the merged commit as `v0.3.0`,
   - creates a draft release with the packages and notes,
   - opens a pull request which sets the next version (`0.4.0`) on `master`.

3. Review and publish the draft release on GitHub.

4. Merge the pull request with the next version. Do not put it off: until then packages
   built from `master` are considered older than the release. CI prints a warning about it.
   No checks run on this pull request, as GitHub does not start workflows for pull requests
   opened by CI. It changes only the version in `CMakeLists.txt`.

The next version is only an assumption, any version may be given to `release.sh` later.

Never create release tags by hand, CI skips versions which already have one.

### When something fails

- **Packages do not build:** nothing is tagged. Rerun the workflow, or merge a fix to
  `master`; the release is attempted again after each merge until it succeeds.
- **The `Tag and draft release` job fails:** use *Re-run failed jobs*. Do not rerun all jobs,
  as with the tag in place it is no longer considered a release. If the draft release already
  exists, delete it first.

### Fixing an older release

To release `0.3.1` without the changes made on `master` since `0.3.0`, create a branch named
`v0.3` from the `v0.3.0` tag, merge fixes and their notes there, and pass it to the script:

```sh
packaging/release.sh 0.3.1 v0.3
```

Everything works as above, except that no pull request with the next version is opened.

## How it works

| What | Where |
|---|---|
| Version | `project(... VERSION x.y.z)` in the root `CMakeLists.txt` |
| Changes | `release-notes/`, `next.md` for unreleased ones |
| Release preparation | `release.sh` |
| Building, tagging, draft release | `.github/workflows/packaging.yml` |
| Helpers of the above | `internal/` |

Versions in the RPM specs and PKGBUILDs (`@VERSION@`) and all changelogs are generated while
building, there is nothing to keep in sync.

A push to `master` is a release when `release-notes/<version>.md` exists for the current
version, but the `v<version>` tag does not.

Between releases `CMakeLists.txt` holds the version being worked on. Packages built then are
marked as older than that version, with the count of commits as a number: `0.4.0~dev123`, or
`0.4.0dev123` for pacman. The agent itself reports plain `0.4.0`.

## Building a package locally

```sh
packaging/internal/build-package.sh deb rdhm-agent /tmp/packages
```

Formats are `deb`, `rpm` and `arch`, components are `rdhm-agent` and `rdhm-monitor`. Tools and
build dependencies of the given format have to be installed, see the workflow for the lists.
A development package is built by default, set `BUILD_NUMBER=release` for the exact version.
