# Independent local VEdit 0.5.2 QA

The 0.5.2 product version was frozen at `a14ed522d8ee4d6be893820bbb54c70d35ddc430`. The complete documentation candidate was frozen at `5e709ff9cee540b3a2d0a6c190b048d88910ca13`. The second commit updates the manual embedded by Qt, so the final Qt build and packages use the complete candidate. The version files and documentation overlay were compared byte for byte with their committed blobs. All dates in the main verification logs use UTC+08:00. [Product source identity](candidate-source.log) · [Complete source identity](final-source.log)

## Build inputs

- The selected Qt6 image is `sha256:21b17947963ee00e16e71fcdd20b4bbb051ab9ad28b988035b12262d8263790b`. Its base layer matches the pinned Ubuntu image. The embedded lock file matches the source and every locked installed package is at its specified version. The toolchain reports Qt 6.10.2, KF6 6.24.0, CMake 4.2.3 and Ninja 1.13.2. [Image evidence](image-inputs.log) · [Base-layer checks](base-image-layers.log)
- The pinned Rust image is `sha256:0798e93a6d3026424dfcda486014462298474a3e773e448e31856028f921a0e0`. It reports Rust 1.99.0 and glibc 2.17. The separate CentOS package probe uses digest `sha256:be65f488b7764ad3638f236b7b515b3678369a5124c47b8d32916d6487418ea4`. The probe uses host kernel `7.0.0-43-generic`; its baseline claim covers glibc 2.17 userspace. [Image evidence](image-inputs.log) · [CentOS host evidence](centos-inputs.log)
- The F2 library and VHDL payload were built offline from checksum-verified archives. The Scala cache was reused with archive hashes and byte comparisons for Scala CLI, Coursier and the Java launcher. The Verible binaries and slang/slang-server inputs match their pins. The Qt tests use locally staged SVN and svnadmin 1.14.5 when those tests need real host tools. [Tool input checks](package-inputs.log) · [F2 build](ksh-f2.log) · [VHDL build](vhdl.log) · [Scala input checks](scala-payload-verify.log) · [SVN input checks](svn-inputs.log)

## Local verification results

| Check | Result |
| --- | --- |
| `bash scripts/gates.sh` on the product version commit | Exit 0 with the lock policy, formatting, Clippy and workspace tests passing. 878 workspace tests passed and four were reported ignored. An earlier attempt omitted Verible from its isolated test checkout and stopped at the explicit missing-tool assertion. The focused test and complete gate passed after staging verified Verible. [Retry log](rust-gate-retry.log) · [First attempt](rust-gate.log) |
| `bash build/gates/lrelease.sh` in the pinned Qt image | Exit 0. 1,909 finished, zero unfinished and zero untranslated. The generated `.qm` SHA-256 was `b43442cf304aadd1ef8f32fdf53558093653d50953298386f33eede9718d2a59`. [Translation log](pinned-lrelease.log) |
| `bash build/gates/docs.sh` on the complete candidate | Exit 0 and release references match 0.5.2. The relative path audit found 37 file links with zero missing targets, including the README's one workbench image. The user guide references no inline screenshot. [Documentation gate](docs-gate.log) · [Link audit](docs-links.log) |
| Preliminary Qt gate on the product version commit | Exit 0, with 94 CTests passing, seven reported skipped for missing SVN or slang-server test inputs, and the xcb smoke passing. The final run adds those inputs. [Initial CTest log](qt-initial-ctest.log) |
| Version on the product version commit | Pinned CLI printed `vedit-app 0.5.2`. Native T6 captured `版本 0.5.2` in Help → About VEdit on the same executable. Its SHA-256 was `3df5fbcbb018bedf7d0f40779c30cce29ec13bf9aae82bc79c451dc2fb91ab6b`. [CLI and binary hash](t6-binary.log) · [Native About and workbench](../workbench-image.md) |
| CLI and C ABI on the complete candidate | Exit 0. `vedit-app 0.5.2` passed all 20 ABI smoke checks. The rebuilt executable uses SHA-256 `e856a07af6ebe069013e9acf76adc9331d1ca9eec909290a21beee580038c6be`. [Final executable and C ABI log](final-version-ffi.log) |
| Native SVN workbench on the product version commit | Xvfb/xcb with SVN and svnadmin 1.14.5. English and Simplified Chinese each reported `SVN-WORKBENCH failures=0`. [Native SVN runs](svn-native.log) |
| Current handbook anchors and packaging tools | All four tested local documentation fragments resolve. The vendored appimagetool and AppImage runtime passed their SHA-256 checks. The local host does not expose `/dev/fuse`. [Anchor audit](docs-anchors.log) · [Packaging inputs](host-pack-inputs.log) |

## Qt gate finding on `5e709ff`

**FAIL.** The complete Qt CTest run exited 8 with 100 passed, one failed and zero CTest skips. All previously skipped SVN and slang-server cases ran. `vedit-diagnostics-product-seam` failed its `seam.annotation-tooltip-has-syntax` assertion. The observed annotation included `expected ';' [slang]` and `expected a declaration name [slang]`, along with an unused-variable warning. The test checks the literal word `syntax` case-insensitively. The checks for the unsaved buffer, visible inline annotation and untouched file on disk all passed. [Complete CTest output](qt-final-ctest.log) · [Assertion](../../../src/workspace/diagnostics/selftests/diagnostics_product_seam.cpp#L309)

A controlled rerun used the same complete candidate build, pinned image and CTest case. With slang-server available, Slang supplied the same tooltip and CTest again exited 8. With only slang-server absent from the resolver paths, Verible supplied `syntax error at "b" [verible]` and CTest exited 0. Release certification remains blocked by the complete Qt gate result. [Slang run](qt-seam-slang-default.log) · [Verible control](qt-seam-verible-fallback.log)

The exact candidate passed a separate native xcb smoke with software rendering on Xvfb. The smoke probe reported `M0-SMOKE ok=1 platform=xcb`, and the rebuilt application reached `launch-ready` and exited 0. The initial `xvfb-run` wrapper waited for a signal from Xvfb inside its container and was stopped. The successful run started Xvfb directly, as the Qt build gate does. [Native final smoke](final-xcb-retry.log) · [Initial wrapper log](final-xcb.log)

## Packages from `5e709ff`

`bash packaging/runtime/build.sh` exited 0. The packer verified all three archives against the same staging AppDir, and an independent `sha256sum --check --strict SHA256SUMS` returned `OK` for all three. The AppImage extract matched the rebuilt executable, the rebuilt probe, the F2 library and both translations byte for byte. The releases were built with the complete candidate's `SOURCE_DATE_EPOCH` (`1796088080`). [Package gate](package-gate.log) · [Archive verification](package/62-verify-release-packages.log)

| Asset | Bytes | SHA-256 |
| --- | ---: | --- |
| `VEdit-0.5.2-x86_64.AppImage` | 974,043,640 | `cde03c896027cf31f9eb2ddcfa5e0b44d526d4158c8dcd09b9f85a663c0b55f6` |
| `VEdit-0.5.2-x86_64.run` | 1,514,270,014 | `5adfb08fa59746f765b5802f86af49215fdabbf640fec1f520e6def445506ecc` |
| `vedit-0.5.2-linux-x86_64.tar.gz` | 1,514,268,715 | `d0960e386e1cd7cd66ebd8c6d99d0e304878e386bccb2bce9a154a681affefca` |
| `SHA256SUMS` | 281 | `e8d3d0a34172e52fa169a9e5112797c3fcadcab71b64867224362f6511e9a880` |

The `release-assets` check counted exactly four files and confirmed that each was below 2 GiB. Local binaries are in `target/release-qa/t4-GLkubF/source-pack/packaging/runtime/out/release/`. [Asset receipt](package/81-release-assets.tsv) · [Checksum manifest](package/SHA256SUMS)

- All three formats started without FUSE and reported `vedit-app 0.5.2`. `.run` forwarded its arguments, preserved the expected failure exit 2 and cleaned its temporary files. A separate `--appimage-extract-and-run` launch reached `launch-ready`. [Archive launches](package/62-verify-release-packages.log) · [AppImage fallback](package/82-appimage-extract-and-run.log)
- The staging AppDir passed the licence gate. The AppDir and extracted AppImage each passed the runtime and F2 checks, including host syntax, user syntax and same-name shadow controls. The distribution includes the private loader, Qt platform plugins, HDL tools and locales. [Shipping checks](package/20-not-shipped.log) · [AppDir isolation](package/40-f2-isolation-appdir.log) · [AppImage isolation](package/61-f2-isolation-appimage.log) · [Runtime manifest](package/runtime-manifest.txt)
- CentOS 7.9 reported glibc 2.17 on the host kernel and passed the AppRun smoke, the no-Git/SVN start and all 20 packaged C ABI checks. The outer AppImage runtime reported its pinned version. A positive control in the Ubuntu Qt image started the same extracted package with Git 2.53.0 and SVN 1.14.5. [CentOS mechanism probe](package/70-centos7-probe.log) · [Host tool control](package/83-host-git-svn.log)
- The delivered slang, slang-server, Verible, diffutils, VHDL LS, GHDL, VSG, Scala CLI and Java passed version assertions. Both bundled SpinalHDL and Chisel examples generated their expected 8-bit Verilog with container networking disabled. [Delivered tool runs](package/80-delivered-tools.log)

The local exercise used X11/Xvfb and CentOS 7 userspace with the host kernel. The current machine has no FUSE device. Hosted merge-tree and publication evidence belong to the corresponding release workflows.
