# T7 verification environment

The checkout HEAD during this environment check was `2a620f5dd97c5ea5d5430a45469034d0e4be0caf`. The smoke tests reused the existing app and FFI cache. T4 needs a fresh build of the accepted writer revisions before judging behavior.

| Component | Identity |
| --- | --- |
| Qt build image | `vedit-qt6-build:local` (`sha256:809c8072ac65be85a15bfc010400f1a0b2cffa10966cfebd4e7dcd0b418360c1`), Qt 6.10.2, KF6 6.24.0, tree-sitter 0.25.9, CTest 4.2.3 |
| Rust build image | `vedit-build:local` (`sha256:0798e93a6d3026424dfcda486014462298474a3e773e448e31856028f921a0e0`) |
| Packaged slang-server | `0.3.1+`, `134f4d0b495bb271bf701b109346ee0b28a348da4388cc408e0b85c191b66459`. The cache and an extracted AppImage contained identical binaries. |
| Slang CLI | `12.1.0+0`, `63cb60a05f6ca57f648b8e2ef6de61ee0a3132c1c9d481f831dba52388832252` |
| SVN and svnadmin | `1.14.5`. The tools in the local wrapper directory delegate to the staged distro executables and scope the staging library path to those processes. |
| Cached app smoke binary | `1e78d722c86b8d0a839eaa9e1be83359f5d8bcdefa21f940ce9b223119681498` |
| Cached `libvd_ffi.a` | `9d8f8e8871bef0560bc508f8fbdd71ada423aaecb6e60c96e3b3d8b350573d43` |

## Shared build and test commands

Use the same `target/qt6-build` and `target/qt6-build.lock` for shared Rust release archive updates, Qt builds and CTest runs. The generated cache and test commands use `/vedit-build` inside the pinned image. The local Docker daemon is rootless. The repository helper `run_in_qt6_container` also handles rootful ownership.

```sh
export VEDIT_SKIP_IMAGE_BUILD=1
export VEDIT_CI_LOG_DIR=target/slang-svn-history-qa/logs
flock target/qt6-build.lock bash scripts/build-qt.sh --no-test

flock target/qt6-build.lock docker run --rm --network none \
  --mount "type=bind,source=$PWD,destination=/vedit-build" \
  -w /vedit-build vedit-qt6-build:local bash -ec '
    export HOME=/tmp/vedit-qa VEDIT_NO_ENV_AUTOCAPTURE=1 VEDIT_QUIET=1
    mkdir -m 700 "$HOME"
    ctest --test-dir target/qt6-build -R "^vedit-app-ffi-abi-selftest$" -V --output-on-failure
  '
```

CTest requires a writable `target/qt6-build/Testing` directory for its logs. The C ABI baseline passed all 20 checks on offscreen Qt. The captured run took 0.09 s and is in `runtime-smoke.log`. The separate xcb baseline passed with `QT_QPA_PLATFORM=xcb QT_OPENGL=software LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a target/qt6-build/cmake/smoke/vedit-m0-smoke`. The standalone xcb FFI invocation was stopped after it stalled. The documented CTest offscreen configuration completed.

For focused slang QA set `VEDIT_SLANG_SERVER=/vedit-build/packaging/runtime/out/slang-server-cache/extract/slang-server` and `VEDIT_SLANG=/vedit-build/build/slang/out/slang` inside the container. The existing `vedit-slang-build-context-e2e` CTest property names `packaging/runtime/out/AppDir/bin/slang-server`, which was absent during T7. Run the test binary directly with the explicit packaged cache path, or provide that packaged executable at the registered runtime path before a full CTest run. Record the actual backend and server identity in either case.

For focused SVN QA prepend `/vedit-build/target/desktop-ux-panes-qt/gui/svn-tools` to container `PATH` and use its absolute `svn` wrapper for `VEDIT_SVN` if necessary. Run `svn --version --quiet` and `svnadmin --version --quiet` before the test. A local `svnadmin create` plus two real commits produced log revisions `r2 r1`. `svn cat` returned `svp_alpha` in r1 and `svp_beta` in r2. The uncommitted change was `svp_working` in `svn diff`.

The MPD evidence gate ID for T4 is `gates`. It reaches the pinned Rust and Qt builds, CTest and xcb smoke as described in `docs/BUILD.md` sections 12 and 14. Reserve the shared build tree before starting that gate. Record the focused acceptance results separately with the applicable T2 or T3 loop.

## T4 fixture plan

- **Slang standalone.** Generate unrelated valid HDL files in nearby directories at the reported traversal scale. Open a small standalone module in real VEdit and assert slang is active. Require outline and diagnostics to settle, exercise navigation, then edit or switch tabs and check that the session still answers. Record timings and the project-independent fixture size.
- **Slang filelist.** Generate a busy filelist with a root-relative include directory, a filelist macro, a definition in another file and a decoy module outside the list. Open the project and exercise outline, diagnostics and navigation before and after an unsaved edit or tab switch. Check the exact source that supplied the definition and use a missing symbol as a negative diagnostic control.
- **SVN file History.** Create a disposable `file://` repository with two tracked files, intervening unrelated commits and multiple distinct contents for the same file. Give the committed revision, dirty disk file, unsaved editor buffer and empty buffer distinct states. Assert the exact revision rows and the content on each compare side. Verify that a revision change uses the previous and selected revisions. Switch among files, untitled and untracked editors and another working copy, including back-to-back transitions, and check that stale rows and results do not surface.
- **SVN Project History.** Use a subdirectory checkout and click a historical changed file different from the active editor. Verify double-click shows that revision's change, and the context menu compares that same historical path against its working-copy file or its own live buffer. Exercise added and deleted paths and a missing working copy. Check the Git history flow separately for regression.
