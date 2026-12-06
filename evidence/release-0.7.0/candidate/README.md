# VEdit 0.7.0 candidate QA

Tested commit `62d72ecadb95274a81cf4901109216611e9e5203` in `qa-070` against the last published tag `v0.6.3` at `042525727b9367690cfca29d21ce858520ec1a3d`. The compiler built the product from the candidate checkout. The Rust crate cache supplied downloaded sources. The cached Slang CLI, Verible binaries, VHDL archives and appimagetool were checked against candidate SHA-256 pins. Slang Server was rebuilt when its cached recipe key failed verification. [Provenance](build-provenance.log)

## Build and test results

| Check | Observed result |
|---|---|
| `bash scripts/ci-qt6.sh prepare-qt` | Pinned Rust release archive, 289 service tests, C ABI header, dependency policy, fmt and Clippy passed. [Summary](hosted-rust-summary.log) |
| `bash scripts/ci-qt6.sh qt-build` | All 628 build steps completed using four jobs. The executable SHA-256 was `698777249c548657ea62e04ce08bf10f1bb56a73d8db5883d097d633076e044a`. [Build summary](qt-f2-summary.log) |
| `bash scripts/ci-qt6.sh qt-tests` | The regular CTest lane passed 111, skipped two SVN tests and failed zero. Both isolated tests passed. The xcb/llvmpipe smoke passed. [Test log](qt-tests.log) |
| Supplemental SVN CTest replay | Both skipped SVN tests passed in a disposable Qt builder with the signed distro packages and explicit `VEDIT_SVN_BIN` and `VEDIT_SVNADMIN` paths. [Test log](qt-svn-explicit.log) |
| Documentation and translation gates | Release references matched 0.7.0. All 1,930 entries finished with zero unfinished or untranslated entries. [Gate log](docs-translations-sdk.log) |
| Compiled version and C ABI smoke | Workspace version `0.7.0` agreed with binary `vedit-app 0.7.0`. All 20 C ABI checks passed. [Version and smoke log](version-and-ffi.log) |
| Integrated compile scheduling regression | The CMake fixture measured three concurrent compiler jobs. Success, one-job replay, and preservation of original failure passed. [Regression log](parallel-build.log) |
| F2 release inputs | All 168 library build steps completed with three jobs. The probe build, G2/G3, library ABI and whitelist checks passed. The package input archive was produced and hashed. [Build summary](qt-f2-summary.log) |
| VHDL payload | The candidate recipe verified the cached GHDL, VHDL LS, CPython and wheel inputs, built CPython and ran the tool version probes. [Payload log](vhdl-payload.log) |
| SDK and template source archives | Both 0.7.0 archives built and extracted. The helper files matched. The Python protocol check covered registration, fragmented UTF-8, coalesced events, update/show and shutdown. [Archive and protocol log](docs-translations-sdk.log) |

The full pinned `bash scripts/gates.sh` run with the candidate's packaged Slang Server loader passed the lock policy, formatting, Clippy and 915 Rust tests. Four opt-in fixture tests remained ignored. The first run had inherited the bare Qt-test Slang Server fixture and failed ten `slang_build_context` tests because that executable requires newer GLIBC symbols than CentOS 7 provides. The private loader ran on glibc 2.17 and all ten cases then passed. [Passing workspace run](rust-workspace-replay.log) · [Initial gate failure](initial-rust-loader-failure.log) · [Direct loader reproduction](bare-slang-loader-repro.log)

## About and workbench

The 1440 × 900 candidate capture came from the native Qt6/Xvfb session at 96 DPI with Simplified Chinese, Noto CJK and the public `tests/fixtures/signal_trace` fixture. It shows `sources.f` in Project, all five Project tabs, active `top.sv` beside `leaf.sv`, the `u0`, `u1` and `io0` instances, the `clk`, `a` and `b` ports, and the two live warnings visible in the reference. The reference's diagnostics header says three diagnostics and the candidate's says two. Timing, memory, focus, caret and small dock alignment differences also account for part of the raw pixel delta of 8.36%. The README continues to attribute its image to the 0.6.0 capture. The current user guide has no inline screenshots. [Candidate workbench](workbench.png) · [README reference](../../../docs/images/vedit-workbench.png) · [Pixel counts](visual-diff.json)

Clicking **帮助 → 关于 VEdit** displayed **版本 0.7.0** in the same process. The dialog and workbench capture hashes are recorded together. [About](about.png) · [Capture hashes](visual-artifacts.log)

## Local release packages

`bash scripts/ci-qt6.sh package` ran to exit 0 with the candidate build and pinned dependency inputs. It built the AppImage, `.tar.gz`, `.run`, plugin SDK and standalone template. Both a separate strict `sha256sum` replay and `bash scripts/ci-qt6.sh release-assets packaging/runtime/out/release` passed. The five-package manifest SHA-256 is `3ebfda1b3c3c128dc2a20f6a00161bfc1df4e4493ceaac8660fc935b7c8fe016`. [Asset names, sizes and digests](assets.tsv) · [Strict checksum replay](package-checksums.log)

- The three base formats extracted to the same AppDir files and links and launched without FUSE. The `.run` installer forwarded arguments, preserved exit 2 on the deliberate failure, and cleaned its extraction directory. [Package launch checks](package-launches.log)
- The packaged application matched the exact built binary byte for byte. AppDir, extracted AppImage, licence and F2 isolation checks passed. The CentOS 7 container ran the application and bundled tools on glibc 2.17 userspace, including startup without host Git or SVN. [Binary and manifest identities](package-app-bytes.log) · [Delivery gates](package-gates.log) · [CentOS 7 results](package-centos7.log)
- The standalone template passed its offline Docker acceptance using the same candidate AppImage. [Plugin author verification](package-plugin-author.log)

The local run did not exercise a FUSE mount because `/dev/fuse` was absent. CentOS compatibility was tested on CentOS 7 userspace with the host kernel. The hosted release PR, annotated tag workflow and public asset downloads use separate evidence.
