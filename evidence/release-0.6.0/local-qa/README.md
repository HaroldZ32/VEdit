# Independent local VEdit 0.6.0 QA

## Final source candidate

The candidate is `00a7304cb6c0910ff976d2ba3b1bb95f70812119`. Both isolated build trees checked out the exact commit at a detached HEAD. The full Rust gate passed dependency policy, formatting and Clippy. Workspace tests reported 886 passed, zero failed and four ignored. The documentation gate passed, and all 56 relative links and anchors audited across nine documents resolved. [Source receipt](00a7304-source.log) · [Rust gate](00a7304-rust-gate.log) · [Documentation gate](00a7304-docs.log) · [Link audit](00a7304-links.log)

The native capture review checked both PNGs and matched their hashes to the capture record. The workbench shows five legible Simplified Chinese Project tabs, `sources.f`, active `top.sv`, separate `u0`, `u1` and `io0` instances, and the `clk`, `a` and `b` ports. The runtime UI source, translation catalogue, resources and public fixture match between the capture and final source. The final rebuild embeds the updated user guide and its own source SHA. The CLI and a fresh native About invocation on that final executable agree on version 0.6.0. The application SHA-256 is `d2c89f82bea68cdf5616b4747fe52247553b20266ac4889517ac26430c8ac870`. [Capture evidence](../workbench-image.md) · [Final source comparison](00a7304-screenshot-source.log) · [Executable identification](00a7304-binary-identity.log) · [Final About dialog](native/about.png)

## Final Qt and native verification

- The pinned Rust stage and `run-qt-gate.sh` executed the same service build, CMake configure and build, CTest and xcb smoke steps as `build/gates/qt6-cxx.sh`. The split invocation mounted the staged SVN, Slang and CJK fonts in the Qt container. All 104 CTests passed, including the previously failing editor language test. The Slang build-context test ran all 11 assertions using the staged server at its CTest path. The Qt smoke reported `M0-SMOKE ok=1 platform=xcb`, and the final bare application passed all 20 C ABI checks. Translation compilation reported 1,948 finished, zero unfinished and zero untranslated. [Command recipe](run-qt-gate.sh) · [Complete gate](00a7304-qt-gate.log) · [Verbose test log](qt/LastTest.log)
- Some tests have internal platform or fixture skips. The offscreen directional-focus case was exercised by running `vedit-editor-area-selftest` under xcb/Xvfb. All 108 assertions passed, including moving and restoring focus in each split direction. [Internal skips](qt/internal-skips.log) · [Native directional checks](00a7304-editor-area-xcb.log)
- Two CTest harnesses skipped their explicit project lint branch after the file set failed to appear. In a separate native session, the final executable opened the public `signal_trace` project with its imported `sources.f`. Using **项目 → 检查工程** changed the dock from `not run yet` to `finished`, with three files, zero errors, zero warnings and `manual`. The runtime logged `LINT-PROJECT engine=slang files=3 … automatic=0`. This covered the end-user path on the fixture. The harness skips remain recorded. [Menu and initial state](native/project-menu.png) · [Completed lint](native/project-lint.png) · [Session output](native/final-native.log)

## Final packages

`bash packaging/runtime/build.sh` produced the three formats from one AppDir at `00a7304cb6c0910ff976d2ba3b1bb95f70812119`. `sha256sum --check --strict SHA256SUMS` passed after creation and during a separate replay. The release-assets gate counted exactly three regular packages and the manifest, with each file below 2 GiB. The local packages are under the isolated candidate's `packaging/runtime/out/release/`. [Run commands](run-pack-gate.sh) · [Packaging gate](00a7304-pack-gate.log) · [Independent checksum replay](package/84-independent-checksums.log)

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| `VEdit-0.6.0-x86_64.AppImage` | 975,084,024 | `2704d38ee2b1f883c1205074c7b21fac2e2b8eb5b50a5502037539088b03c659` |
| `VEdit-0.6.0-x86_64.run` | 1,515,529,724 | `4ff33df518c0129c684d77da7c822cf2b7a8c05538dbf9ff88148bf3a4e05993` |
| `vedit-0.6.0-linux-x86_64.tar.gz` | 1,515,528,425 | `44e66a7f1147f6425eab4926fdf668f70f3765d8a06065952d9cac31ee27a7d4` |
| `SHA256SUMS` | 281 | `8bb782db2764a114fba413229f94f1f220b27e68a7f0c53470f187762ed38e4d` |

- AppDir passed its delivery, licence and runtime checks. Both AppDir and the extracted AppImage passed the F2 checks, including the host and user syntax isolation controls and the same-name shadow control. The AppImage's product binary, probe, F2 library and two translation files matched the candidate build byte for byte. [Delivery invariants](package/15-delivery-invariants.log) · [Licence check](package/20-not-shipped.log) · [AppDir F2](package/40-f2-isolation-appdir.log) · [AppImage F2](package/61-f2-isolation-appimage.log)
- All three formats matched the staging AppDir, launched without FUSE and displayed `vedit-app 0.6.0`. The `.run` forwarded arguments, preserved the expected exit 2 from a deliberately invalid fixture and removed its temporary files. A separate AppImage `--appimage-extract-and-run` launch reached `launch-ready`. [Format checks](package/62-verify-release-packages.log) · [AppImage fallback](package/82-appimage-extract-and-run.log)
- The packaged product launched with an empty host `PATH` in CentOS 7.9 and with the real Git 2.53.0 and SVN 1.14.5 clients in the pinned Qt image. The CentOS probe reported glibc 2.17 and used the host kernel. With network disabled, the packaged executable passed all 20 C ABI checks, pinned tool version checks and both offline Scala examples. SpinalHDL and Chisel generated their expected 8-bit RTL. [CentOS launch](package/70-centos7-probe.log) · [Git and SVN control](package/83-host-git-svn.log) · [Delivered tools and offline examples](package/80-delivered-tools.log)

This run covers local Linux x86_64 and native X11/xcb through Xvfb, including CentOS 7 userspace on the host kernel and FUSE-free launches. A FUSE device was unavailable. Native Wayland, the CentOS 7 kernel, the GitHub merge-test build, tag publication and public download bytes have separate acceptance evidence.

## Preliminary build

The version commit was `11bfd39693e8b56c12d7114ca0bfaa430cbb8fd9`. The independent Qt6 build produced `vedit-app 0.6.0`, SHA-256 `f74985749159c959eb2428f6fc255c518ddfbbb12fdb0f0ca46a7dd82c6876ce`. The executable contains the full source commit and passed all 20 C ABI checks. The same build supplied the native workbench and About captures. [Build](preliminary/00-screenshot-binary-build.log) · [C ABI](preliminary/13-first-binary-ffi.log) · [Capture evidence](../workbench-image.md)

| Check on `11bfd39` | Observed result |
| --- | --- |
| `bash scripts/build-qt.sh --rust-only` | The service library and C ABI header built. The focused Rust suite passed 283 tests. [Test log](preliminary/rust-service-tests.log) |
| `bash scripts/gates.sh` | The lock policy and formatting passed. Clippy exited 1 on `clippy::expect_used` in `crates/vd-deeplint/tests/catalog.rs`. [Full gate](preliminary/08-rust-workspace-gate.log) |
| `cargo test --workspace --locked` | In the pinned Rust image, 886 tests passed, none failed and four were ignored. [Workspace run](preliminary/11-rust-workspace-tests.log) |
| Qt6 configure, build and CTest | 103 tests passed, one failed and none were skipped. `vedit-editor-language-tests` first failed at manual `-F` path completion, with subsequent assertions also failing. The same executable passed in isolated offscreen and xcb runs and then passed three isolated repetitions with the gate environment. The old 0.5.2 executable also passed in the offscreen control. The difference between the full run and focused runs remains unexplained. [CTest](preliminary/qt-ctest.log) · [Focused replays](preliminary/15-language-gate-replay.log) · [Three gate-environment replays](preliminary/19-language-gate-env-replay.log) · [Prior control](preliminary/16-language-prior-control.log) |
| Native xcb window smoke | `M0-SMOKE ok=1 platform=xcb`. The application reached `launch-ready` inside the pinned Qt image under Xvfb. [Native log](preliminary/17-native-xcb-replay.log) |
| `bash build/gates/lrelease.sh` | 1,948 translations completed, zero unfinished or untranslated. The `.qm` SHA-256 was `8d8b9012f056d36ce2442a4db289b5db1d2f607fac8c24a8e7dfdaadf92703d2`. [Translation log](preliminary/01-version-lrelease.log) |
| `bash build/gates/docs.sh` | The version commit still had 0.5.2 examples. The documented release candidate at `7a30d85039e7ceb15b7b5c6718fda9fee4482ff1` passed. [Version commit](preliminary/04-version-snapshot-docs.log) · [Documented commit](7a30d85-docs.log) |

## Reusable inputs

The local images match the pinned Qt lock and base filesystem layers and the previous release's measured image IDs. The Slang and Verible binaries, slang-server archive, F2 source, VHDL archives and Scala archives passed checksum checks. The reused Scala CLI, Coursier and Java executables match the pinned archives. The SVN 1.14.5 Debian packages passed checksum checks, and `svn` and `svnadmin` ran in the Qt image without a library path override. A first comparison used the Scala CLI directory as its input and exited 2. The comparison against the executable passed. [Image and AppImage tools](preliminary/pinned-inputs.log) · [Build input stage](preliminary/stage.log) · [Archive verification](preliminary/02-package-inputs.log) · [Corrected comparison and SVN stage](preliminary/03-package-inputs-stage.log) · [SVN versions](preliminary/07-qt-svn-versions.log)

The pinned Qt image rebuilt the VHDL payload with previously compiled CPython 3.12.8 and checksum-verified tool archives. The F2 KSyntaxHighlighting library passed the upstream-ABI and whitelist behavior checks after an offline build from the pinned source. Its SHA-256 is `aac288a16e508d529e9ae275daf4e3766fe4309a68c2b93ed16083d252785fa6`. [VHDL build](preliminary/05-vhdl-payload.log) · [F2 build and probes](preliminary/18-f2-build.log)
