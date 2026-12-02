# SVN VCS pane watch budget

The fixture used a local SVN working copy with 384 subdirectories and 386 tracked files. The original pane registered 780 watch paths across a 5.5-second idle window and started zero status jobs. After the deep changes it still had 779 paths. The final pane had zero registered paths at both ends of the idle window and after the deep changes. It started two idle status jobs and detected the deep tracked-file edit, create and delete through polling. Manual SVN refresh, SVN writes, and Git save and activation refresh passed. [Original failure](baseline.log) · [Final run](final-711.log)

The first zero-watch implementation left a clean header at r3 when the test ran an external `svn update` and then restored the original `.svn/wc.db` mtime. The repair advanced that header to r4 in the same scenario and reached r5 on the ordinary mtime path. With a controlled asynchronous source, the repair started one info request across a refresh burst, retried the first failed request after 15,198 ms, and showed r2 after switching roots while discarding the old root’s r99 response. A held status request also stayed single and produced one coalesced follow-up after completion. [Metadata failure](metadata-before.log) · [Final run](final-711.log)

The original watch baseline failed three of 703 pane checks. The pre-repair metadata baseline failed four of 711. CTest exited 8 for each. The final run passed all 711 pane checks and both CTests in 67.61 seconds. The `.log` files contain selected lines copied verbatim from each run. [Original failure](baseline.log) · [Metadata failure](metadata-before.log) · [Final run](final-711.log)

## Reproduce

Run from the PR checkout on Linux as a regular user with a C++20 toolchain, Qt 6.5 or newer with the offscreen platform plugin, CMake 3.20 or newer, Ninja, Git, `svn` and `svnadmin`. The recorded run used `vedit-qt6-build:ci-ubuntu-mirror-t25-8e1d491d` and SVN 1.14.5. The commands below run the same standalone lane with tools on `PATH`. The Rust bootstrap also uses Docker and needs the Slang CLI in `build/slang/out/slang`.

```sh
set -eu
test -x build/slang/out/slang || bash build/slang/build.sh
VEDIT_CI_LOG_DIR=target/svn-watch-rust-logs bash scripts/build-qt.sh --rust-only
test -s target/release/libvd_ffi.a

build_dir=target/svn-watch-lane
cmake -S src/workspace/vcs -B "$build_dir" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$build_dir" -j 4
install -d -m 0700 "$build_dir/xdg-runtime-vcs"
export VEDIT_SVN_BIN="$(command -v svn)"
export VEDIT_SVNADMIN="$(command -v svnadmin)"
"$VEDIT_SVN_BIN" --version --quiet
"$VEDIT_SVNADMIN" --version --quiet
ctest --test-dir "$build_dir" --output-on-failure -V
```

For a regression comparison, run the pane test with `ctest --test-dir "$build_dir" --output-on-failure -V -R '^vedit-workspace-vcs-selftest$'`. Use a disposable copy of the PR checkout and replace `vcs_panel.cpp` and `vcs_panel.h` with the versions from base commit `504798b06b459241214eb4653f5f32915c1ccac4` for the original watch regression, or from the first zero-watch implementation for the metadata regression. Keep the PR’s `vcs_selftest.cpp` and rebuild after swapping sources. The original 703-check transcript used an earlier fixture revision. The 711-check run used a three-file `git diff --binary` over those pane and selftest files with SHA-256 `a892b9409c64e3568ff312fa3fc6754f4515c07b327e40f00e546e471006f450`.

## Bounds

- The pane’s SVN watch budget is zero. The normal status timer waits 2.5 seconds after completion. The idle test allows one to three status starts in 5.5 seconds, and the deep edit and create/delete checks each allow seven seconds. The root-switch check observes zero additional starts for three seconds after the new root settles.
- Background SVN info becomes due 15 seconds after its last completion, including failures, and starts on a successful status poll when the pane can accept it. An mtime change, manual refresh or write can trigger it earlier. The preserved-mtime and first-failure checks each allow a 20-second wait. Busy jobs can delay the next background request.
- The lane exercises the production pane and Rust VCS FFI offscreen with local `file://` SVN, plus a controlled source for async timing and root changes. Watch counts cover the pane’s registrations. Host inotify settings were untouched. Packaged desktop, remote SVN and Slang handshake behavior are outside the measured scope.
