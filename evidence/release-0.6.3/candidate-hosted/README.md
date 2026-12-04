# VEdit 0.6.3 hosted release candidate

[PR #53](https://github.com/HaroldZ32/VEdit/pull/53) targets `main` with head `2a2118422768fc4a732953926884a479f222d4ae`. The tested merge commit `62a05af9e9fd0288717b429a48bd962aa8936da5` has that head and base `53e03bf4a3fb666e8846801823e679e7c27bd698` as its parents. Its source tree matches the PR head. The [source and tree IDs](source.json), [Scala checkout](scala-checkout.log), and [Qt and package checkout logs](hosted.log) trace the tested code to [CI run 47308847078, attempt 1](https://github.com/HaroldZ32/VEdit/actions/runs/47308847078/attempts/1). The attempt finished successfully at 2026-12-04 10:24:32 UTC. [Attempt metadata](run.json) · [Jobs and steps](jobs.json)

## Hosted results

- The candidate’s Qt6 job succeeded. Its compiled binary printed `vedit-app 0.6.3`. The translation gate reported 1,954 finished, zero unfinished and zero untranslated. The CTest counts below come from the individual result rows in each build’s Qt6 job log. [Candidate Qt6 job](https://github.com/HaroldZ32/VEdit/actions/runs/47308847078/job/144963121490) · [Selected output](hosted.log)
- The package job matched all three formats to the AppDir and started all three without FUSE. The `.run` also started with Git and SVN absent, forwarded arguments, preserved the application’s exit status 2, and removed its temporary extraction. F2 passed positive, host and user reverse, and same-name shadowing controls. [Packaging job](https://github.com/HaroldZ32/VEdit/actions/runs/47308847078/job/144972338678) · [Selected output](hosted.log)
- The CentOS 7.9 container reported glibc 2.17 and 325 application smoke checks with zero failures. The C ABI self-check reported 20 checks with zero failures. The delivered-tool probe checked Slang, `slang-server`, Verible, `diff`, `vhdl_ls`, GHDL, VSG, Scala CLI and Java, then generated RTL from the SpinalHDL and Chisel examples with networking disabled. The container uses the GitHub runner kernel. [CentOS and delivered-tool output](hosted.log)

### CTest results by build

| Build | Regular (passed / skipped / failed) | Isolated (passed / skipped / failed) | Total (passed / skipped / failed) |
| --- | ---: | ---: | ---: |
| PR #53 candidate, run `47308847078` attempt 1 | 100 / 8 / 0 | 2 / 0 / 0 | 102 / 8 / 0 |
| `v0.6.3` tag, run `47316441212` attempt 1 | 100 / 8 / 0 | 2 / 0 / 0 | 102 / 8 / 0 |

Both builds skipped the same eight regular tests.

- `vedit-svn-workbench-selftest`
- `vedit-realtime-context-e2e`
- `vedit-realtime-hierarchy-e2e`
- `vedit-filelist-authority-e2e`
- `vedit-filelist-authority-config-e2e`
- `vedit-filelist-authority-include-e2e`
- `vedit-filelist-authority-wrapper-e2e`
- `vedit-svn-workspaces-selftest`

[Log excerpts and per-build counts](ctest-summary.log) · [Tag Qt6 job](https://github.com/HaroldZ32/VEdit/actions/runs/47316441212/job/144987747358)

## Artifacts

Each name includes the tested merge SHA and attempt. The package job’s upload log and the [artifact API response](artifacts.json) agree on all four IDs. The table uses the payload byte counts from the [package job’s release asset report](hosted-release-assets.tsv). Artifact ZIP sizes and digests are recorded separately in the API response.

| Payload | Bytes | Actions artifact ID |
| --- | ---: | ---: |
| `VEdit-0.6.3-x86_64.AppImage` | 1,078,372,856 | [15830312274](https://github.com/HaroldZ32/VEdit/actions/runs/47308847078/artifacts/15830312274) |
| `VEdit-0.6.3-x86_64.run` | 1,618,776,441 | [15830287390](https://github.com/HaroldZ32/VEdit/actions/runs/47308847078/artifacts/15830287390) |
| `vedit-0.6.3-linux-x86_64.tar.gz` | 1,618,775,142 | [15830172669](https://github.com/HaroldZ32/VEdit/actions/runs/47308847078/artifacts/15830172669) |
| `SHA256SUMS` | 281 | [15830118011](https://github.com/HaroldZ32/VEdit/actions/runs/47308847078/artifacts/15830118011) |

## Independent download and launch checks

All four downloaded ZIPs matched the GitHub API byte counts and digests. `bash scripts/ci-qt6.sh release-assets` and `sha256sum --check --strict SHA256SUMS` both passed against the downloaded contents. All four local payload names, sizes and digests matched the package job’s report byte for byte. [Checks](checks.log) · [Local payload hashes](release-assets.tsv) · [Downloaded SHA256SUMS](SHA256SUMS)

- AppImage extract-and-run, tarball `AppRun`, and the `.run` installer each printed `vedit-app 0.6.3` and exited 0. Qt emitted `QThreadStorage` cleanup messages to stderr during the version calls.
- AppImage extract-and-run passed the application self-check with 325 checks and zero failures. The tarball and `.run` reached `launch-ready` and exited 0 with offscreen Qt. The `.run` started with an empty `PATH` and reported both Git and SVN missing.
- The tarball opened **Help → About VEdit** in xcb under Xvfb on a clean profile. `xwininfo` identified the dialog, and both visual inspection and OCR confirmed `Version 0.6.3`. The first OCR filter expected the product and version together and was corrected against the saved capture. [About screenshot](about.png) · [Checks and screenshot digest](checks.log)

Local checks used x86_64 Linux 7.0.0-43-generic and glibc 2.43. The temporary packages and extraction trees were held on `/tmp`. The checkout’s final HEAD was `042525727b9367690cfca29d21ce858520ec1a3d`, which shares its tree with the PR head and the tested merge. The local `scripts/ci-qt6.sh` and `Cargo.toml` matched the PR blobs. This evidence covers the PR artifacts and the tested userspace and display paths.
