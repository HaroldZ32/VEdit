# VEdit 0.6.2 local release candidate

The candidate on `release/0.6.2` was built and tested on December 4, 2026 (UTC+08:00) at commit `3121abd8b85205c7b422f2390a079178b26b20a3`, tree `113ecd3c353e710439753e85e49841ed4a30f8c4`, and `SOURCE_DATE_EPOCH=1796345042`. The previous public tag was `v0.6.1` at `b51ed893be10a5192402159cc3aa5f483e41003d`. The release base `ca79b5bbd7a90931bfd3beaf84bc86644e7019c3` includes PRs #46–49. Tracked files and the index matched the tested commit before and after packaging. [Source and pin checks](logs/preparation.log) · [Source identity](logs/source.txt) · [Release notes](../../docs/releases/0.6.2.md)

## Source gates

| Command or surface | Result |
| --- | --- |
| `bash scripts/gates.sh` | Initial exit 1 because the pinned Verible binaries lacked the discovery link required by `real_tools`. All three Verible hashes passed after restoring the link. Repeating the same gate exited 0. Dependency policy, rustfmt, Clippy and 909 Rust tests passed. Four opt-in tests requiring scale fixtures remained ignored. [Initial log](logs/rust-gate.log) · [Verible inputs](logs/verible-input.log) · [Rerun](logs/rust-gate-retry.log) |
| `bash build/gates/qt6-cxx.sh` | Pinned Git-aware build produced the Rust FFI library and passed 286 service tests. Qt configured and built, then CTest recorded 105 passed, 2 skipped, 0 failed. The container's exit event was 0 and the llvmpipe xcb smoke reported `M0-SMOKE ok=1`. The outer console log ends during CTest. [Rust service tests](logs/rust/23-cargo-test.log) · [CTest](logs/qt/33-qt6-ctest.log) · [Container exit and smoke](logs/qt-exit.txt) |
| Real SVN clients and project lint | The two SVN tests skipped by CTest passed with SVN 1.14.5. An initial focused run exited 0 with a skip because the fixture-specific SVN variables were missing. With `VEDIT_SVN_BIN` and `VEDIT_SVNADMIN` set, the workbench, workspaces and file comparison suites exited 0. Git 2.53.0 and SVN 1.14.5 also passed all 722 full VCS assertions. The narrower Qt diagnostics harnesses skipped their explicit lint branch. Native **项目 → 检查工程** scanned all three files of the public example with zero CLI diagnostics. [Initial SVN skip](logs/qt-svn.log) · [SVN replay](logs/qt-svn-real.log) · [VCS replay](logs/qt-vcs-real.log) · [Manual lint](gui/manual-lint.log) |
| `bash scripts/ci-qt6.sh version`, `bash build/gates/docs.sh`, `bash build/gates/lrelease.sh` | Exited 0. Version `0.6.2`, 44 relative link targets and 5 anchors resolved in 9 current documents, and 1,954 translations finished with zero unfinished or untranslated. [Docs and version](logs/docs.log) · [Links](logs/document-links.log) · [Translations](logs/lrelease.log) |
| Patched Slang Server | Rebuilt from the hash-checked archives with the pinned Qt image. Version `0.3.1+2ad996f-vedit.9ca1b597c400`. The live-build probe diagnosed an absent module and cleared the diagnostic after correcting the unsaved buffer. The Qt build-context case also passed all 11 assertions with the new AppDir wrapper. [Binary identity](logs/slang-server-identity.log) · [Live probe](logs/slang-live-build.log) |

The pinned Qt image was `sha256:675ee2a62f2518aae8a61905e4c28c40dc1f780e75afb007082dca4bc6f9daf5`. The pinned Rust image was `sha256:0798e93a6d3026424dfcda486014462298474a3e773e448e31856028f921a0e0`. The release reused checksum-verified Slang CLI and Verible inputs and prior F2, VHDL and prewarmed Scala payloads with unchanged recipe inputs. [Images](logs/images.txt) · [Input checks](logs/preparation.log)

## Local assets

`bash packaging/runtime/build.sh` and the supplemental package checks exited 0. All four files below are in `packaging/runtime/out/release/`. `sha256sum --check --strict SHA256SUMS` verified all three packages. `bash scripts/ci-qt6.sh release-assets packaging/runtime/out/release` confirmed the four expected files and the 2 GiB limit. [Console](logs/package-console.log) · [Asset receipt](logs/package/assets.tsv) · [Package manifest](logs/package/SHA256SUMS)

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| `VEdit-0.6.2-x86_64.AppImage` | 974,424,568 | `79f18477ad18009a8c1cf00262b1371f6911fdbae9fcbeeb23f5c61b91167630` |
| `VEdit-0.6.2-x86_64.run` | 1,514,884,096 | `3d184e17c4c870f02c00f0caecfcdfee6b20547f1399a23e6379a8d602240583` |
| `vedit-0.6.2-linux-x86_64.tar.gz` | 1,514,882,797 | `a9eeda651efa60c751c8b187c51d7aa825b7bbde922c1c7eeaaa09ad98d0d648` |
| `SHA256SUMS` | 281 | `7e6f9e9fb895732e19bf626636e72ec24809af576424e7af90d2aaa8daa17127` |

- All three packages matched the staged AppDir, launched without FUSE, and returned `vedit-app 0.6.2`. AppImage extract-and-run reached `launch-ready`. The `.run` started with an empty host `PATH`, propagated deliberate exit 2, and cleaned its temporary extract. [Three-format checks](logs/package/62-verify-release-packages.log) · [Extract-and-run](logs/package/appimage-extract-and-run.log)
- AppDir and the extracted AppImage each passed all 25 F2 checks, including host and user data leakage controls and same-name shadowing. The license gate passed all nine checks. The packaged application matched the bare build, embedded the frozen Git SHA, and had SHA-256 `9c8d8df8e55e5af0812698c6f28b4b59ad403faa379416b754ec04cfd6b974fc`. Candidate translations, the F2 probe, pinned HDL binaries, Slang Server licenses, and GNU diff source were checked against their inputs. [AppDir isolation](logs/package/40-f2-isolation-appdir.log) · [AppImage isolation](logs/package/61-f2-isolation-appimage.log) · [License gate](logs/package/20-not-shipped.log)
- CentOS 7.9 with glibc 2.17 passed application selfcheck, startup without host Git and SVN, and all 20 C ABI fixture checks. Pinned HDL and Scala tools reported the expected versions and both SpinalHDL and Chisel generated RTL offline. The packaged app also reached `launch-ready` with real host Git and SVN. [CentOS probe](logs/package/70-centos7-probe.log) · [Tool and FFI checks](logs/package/delivered-tools.log) · [Host VCS launch](logs/qt-svn-real.log)

## Workbench and coverage

The bare candidate displayed `版本 0.6.2` in Help → About. The 1440 × 900 workbench used xcb/Xvfb at 96 DPI, Noto CJK, Simplified Chinese, an isolated profile and the public `signal_trace` fixture. Candidate and README reference both show active `top.sv`, imported `sources.f`, five Project tabs, `u0`/`u1`/`io0`, and `clk`/`a`/`b`. Independent review confirmed that the existing alt text accurately describes the attributed 0.6.0 reference. The visual comparison found differences in 13,871 of 1,296,000 pixels (1.07%), including dock placement and dynamic display values. [Candidate workbench](gui/workbench.png) · [About](gui/about.png) · [Session](gui/session.log) · [Capture hashes](gui/SHA256SUMS) · [Visual comparison](gui/diff.json)

CentOS coverage is userspace on the host kernel. The machine had no `/dev/fuse`. Direct FUSE mounting, a native CentOS 7 3.10 kernel, and native Wayland are outside these local checks. GitHub release publication and public downloads are covered by the subsequent hosted workflow.
