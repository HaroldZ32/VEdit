# VEdit 0.6.2 independent candidate acceptance

**PASS for the local candidate and its promotion to the release PR.** On 2026-12-04 (UTC+08:00), I tested the packages built from `3121abd8b85205c7b422f2390a079178b26b20a3`, tree `113ecd3c353e710439753e85e49841ed4a30f8c4`. The release checkout advanced to `02236410add43f7df2c76bedb79c931ec1cf8ef7` during review. `git diff --name-status <candidate> HEAD` listed only additions under `evidence/release-0.6.2/`. All three `bin/vd-app` binaries embed the full candidate SHA and match the Qt build byte for byte. [Checkout and hash checks](archive-checks.log) · [Payload replay](payload-replay.log) · [Release checklist](../../../docs/RELEASING.md)

## Release gates

I checked the candidate's Rust dependency policy, fmt, Clippy and 909-test results, Rust C ABI 286-test run, Qt build and CTest results, the xcb window smoke, and the translation record. CTest had 105 passes, two SVN skips and zero failures. The separate real-SVN replay covered both skipped suites. The translation gate reported 1,954 finished strings, zero unfinished, and zero untranslated. I separately ran `bash scripts/ci-qt6.sh version` and `bash build/gates/docs.sh` in the release checkout. Both exited 0 and the current release references matched `0.6.2`. [Rust](../logs/rust-gate-retry.log) · [C ABI](../logs/rust/23-cargo-test.log) · [CTest](../logs/qt/33-qt6-ctest.log) · [Real SVN](../logs/qt-svn-real.log) · [xcb](../logs/qt-exit.txt) · [Translations](../logs/lrelease.log) · [Independent docs gate](docs-gate.log)

## Real release assets

`sha256sum --check --strict SHA256SUMS` passed for all three packages. I independently measured all four files with `stat` and `sha256sum` and matched the package receipt. Each was below 2 GiB. [Independent measurements](archive-checks.log) · [Package receipt](../logs/package/assets.tsv)

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| `VEdit-0.6.2-x86_64.AppImage` | 974424568 | `79f18477ad18009a8c1cf00262b1371f6911fdbae9fcbeeb23f5c61b91167630` |
| `VEdit-0.6.2-x86_64.run` | 1514884096 | `3d184e17c4c870f02c00f0caecfcdfee6b20547f1399a23e6379a8d602240583` |
| `vedit-0.6.2-linux-x86_64.tar.gz` | 1514882797 | `a9eeda651efa60c751c8b187c51d7aa825b7bbde922c1c7eeaaa09ad98d0d648` |
| `SHA256SUMS` | 281 | `7e6f9e9fb895732e19bf626636e72ec24809af576424e7af90d2aaa8daa17127` |

`--appimage-extract`, `tar -xzf`, and `.run --extract` produced identical AppDir contents and symlink targets by `diff -qr --no-dereference`. Each had 13,673 files, 2,380 directories and 207 symlinks. Modes matched the staged AppDir. `unsquashfs -lln` showed mode `0755` for all 2,380 archived AppImage directories, whose modes the AppImage extraction runtime changes on disk. The executable SHA-256 was `9c8d8df8e55e5af0812698c6f28b4b59ad403faa379416b754ec04cfd6b974fc` in all three payloads. [Payload replay](payload-replay.log) · [Mode comparison](modes-and-gui-hashes.log)

All three extracted launchers printed `vedit-app 0.6.2` and passed `--selfcheck-ffi crates/vd-ffi/tests/fixtures/project` with 20 checks and zero failures. Each format reached `launch-ready` by its no-FUSE path. The `.run` started with an empty host `PATH`, propagated exit 2 from a deliberately invalid fixture, and left no temporary extraction. Packaged xcb/Xvfb startup reached `window-shown` and `launch-ready`. The candidate About window displays `版本 0.6.2`, and the images passed their saved hashes. The README image and alt text accurately describe the attributed 0.6.0 reference. I verified the same pictured controls, labels and fixture in the 0.6.2 capture. [Payload and wrapper replay](payload-replay.log) · [Packaged xcb startup](xcb-startup.log) · [About](../gui/about.png) · [Workbench](../gui/workbench.png) · [README](../../../README.md)

## Runtime and isolation

I reran `bash packaging/runtime/verify-f2-isolation.sh --appdir <extracted AppImage>` and observed 25 passes. All six whitelist definitions came from the AppDir. The host and user leak controls and higher-version same-name shadow behaved as expected. The candidate's package license gate reported `DELIVERY_BLOCKED=no`. [Independent F2](f2-replay.log) · [License gate](../logs/package/20-not-shipped.log)

The extracted AppImage was mounted read-only in the pinned CentOS 7.9.2009 image `sha256:be65f488b7764ad3638f236b7b515b3678369a5124c47b8d32916d6487418ea4` with `docker run --network none`. The container reported glibc 2.17 and host kernel `7.0.0-43-generic`. The application passed 20 C ABI checks and 325 workbench checks and launched with neither host Git nor SVN on `PATH`. The shipped tools ran, including Slang Server `0.3.1+2ad996f-vedit.9ca1b597c400` and GNU diffutils 3.3. Both Scala examples generated RTL offline. [Independent CentOS replay](centos-repo-replay.log)

## Setup observations and limits

- The first `.run --extract` attempt used a pre-created destination. A fresh destination worked. The initial tool inventory looked for `bin/diff`. The executable is at `usr/lib/vedit/file-compare/diff`, and its version check passed on CentOS. [Initial archive check](archive-checks.log) · [Inventory probe](archive-replay.log) · [Final replay](payload-replay.log)
- The first CentOS C ABI fixture mount omitted the repository ancestry and failed `ffi.vcs.backend-detected`. Mounting the release checkout read-only and using the documented fixture path passed all 20 checks. [Initial fixture mount](centos-replay.log) · [Final replay](centos-repo-replay.log)
- The additional full `--selfcheck` run on xcb timed out at 100 seconds after `close.split.editor-editable`. The documented offscreen workbench run passed 325 checks and the packaged xcb startup check exited 0. Direct FUSE mounting, the CentOS 7 native 3.10 kernel and native Wayland were outside local coverage. [Supplemental xcb run](xcb-replay.log) · [Packaged xcb startup](xcb-startup.log) · [Offscreen selfcheck documentation](../../../docs/FINAL-ACCEPTANCE-MATRIX.md)
- The MPD loop `loop-20261204T004101-1628f8` pins the outer workspace. Its default `docs` gate did not execute the candidate's version-aware command. The exact release-checkout docs gate and package logs above support this verdict.

Hosted release PR checks, the annotated tag build, and independent public download verification are subsequent acceptance stages. [Release workflow](../../../docs/RELEASING.md#6-github-actions-验证与发布qt-产品线)
