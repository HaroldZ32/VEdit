# Realtime outline with a failed deep alias

The product sources in the nested checkout at `a202598` match `cf44fa2`. The intervening commit contains independent review evidence only. Use the existing `target/outline-debug/qt` build at its configured `/vedit-build` container path and the pinned Qt image `sha256:eef5d09cf639998ef7d3834fc8f9d41e71f1f947be1afa2f673e14b07fca1050`.

## Reproduction plan

- Scope propagation hypothesis. Force the macro snapshot of the leaf's provider to exit 23 while catalog and LSP runs remain real. Check whether the top uses normal diagnostics after the required leaf alias is skipped. Open an unrelated imported source under the same fault as a control.
- Catalog hypothesis. Check that the catalog publishes both dependency edges and that only the top and child are primary realtime inputs on recovery.
- Backend/build hypothesis. Rebuild the Qt test executable in the pinned image and check the real backend can publish a genuine missing-module issue under the same fault for the unrelated source. Remove the fault and check the real backend can resolve the leaf on the next edit.

## Artifacts

The regression fixture and CTest entry are intended deliverables. The fixture uses Qt-owned temporary files and directories. CMake intermediates and CTest results stay in the existing ignored `target/outline-debug/qt` directory. New RED, GREEN, and X11 logs will stay alongside this record. A Slang CLI control writes a disposable copy of the fixture inside an isolated container and logs the compiler output here. No other instrumentation or permanent environment changes were used.

## Results

- The pre-fix Qt test failed twice. The final RED run exited 8 and printed `MACRO-UNUSED-ALIAS pass=1 catalog_chain=1`, `skipped 1 of 4 Slang project library aliases`, and `MACRO-DEGRADED pass=0`. The top's Outline reported normal analysis with an empty reason and lost the width diagnostic from its reference to the leaf. The unrelated file had live diagnostics for `unrelated_missing`. The false leaf error was visible in the native CLI control at `child.sv:1:15` as `unknown module 'leaf'`. Reinstating the alias changed that error to `cannot refer to element 8 of 'logic[7:0]'` at the top's use site. Each CLI invocation exited 1 for its respective diagnostic. [Qt RED](deep-alias-red.log) · [Slang control](deep-alias-native-cli.log)
- The repaired code retains macro snapshot errors by library source. Realtime scope checks catalog children below the selected primary files and applies the source-only fallback when a reachable alias failed. The top and direct child remain the only primary inputs. The Qt test confirmed a source-only outline with `Slang exited with code 23`, zero issue rows, hidden diagnostic counts, and an updated module name after an unsaved edit. Removing the fault and editing again restored normal analysis, `logic[7:0]` at the leaf reference, and the genuine `genuinely_missing` issue. The unrelated file and existing skipped-library cases stayed live. CTest exited 0 with `100% tests passed, 0 tests failed out of 11`. [Qt GREEN](deep-alias-green.log)
- The same Qt fixture passed through X11/xcb on Xvfb, exit 0. The log records the rebuilt executable and tool hashes. The fixture covers catalogued module dependencies below an imported active file. [Qt X11](deep-alias-xcb.log)

## Re-run

From the nested checkout, mount it at `/vedit-build` read-only in the pinned image. Also mount `target/outline-debug/qt` at its matching path read-write for build and CTest outputs. The existing build directory belongs to the image's build user. A preliminary run with the host UID/GID exited 1 on Ninja and CMake write permissions. Running with the image's default user and only the build directory writable resolved it.

```sh
export VEDIT_SLANG=/vedit-build/target/outline-debug/bin/slang
export VEDIT_SLANG_SERVER=/vedit-build/target/outline-debug/bin/slang-server
export VEDIT_VERIBLE_LS=/vedit-build/target/outline-debug/bin/verible-verilog-ls
cmake --build target/outline-debug/qt --parallel 4 --target \
  vedit-realtime-context-e2e vedit-realtime-depth-switch-e2e \
  vedit-workspace-diagnostics-selftest vedit-module-closure-e2e vedit-slang-build-context-e2e
ctest --test-dir target/outline-debug/qt --no-tests=error -V \
  -R '^vedit-(realtime-.*|reparse-fallback-e2e|workspace-diagnostics-selftest|module-closure-e2e|slang-build-context-e2e)$'
```

For the X11 run, use the display returned by `Xvfb -displayfd` and run the same binary with `QT_QPA_PLATFORM=xcb`, `VEDIT_NO_ENV_AUTOCAPTURE=1`, and `--ordered-macro-leaf-failure`.

## Log hashes

```text
cec5ea6dbf019a3fd9c0bd2acf6b74daa968fdbb9aaf0fe0353282c355612939  deep-alias-red.log
f1be6b69f3d91facd81a4ccaf82ed3c41f9eb96c1d507eecf82260e0307d504e  deep-alias-green.log
b32e89d65119e11688def8c11b0b44864ce00d5a5b7701a5584ccd7171807b30  deep-alias-xcb.log
318527612e627c2f81c951fc7e24eb9e626056d7cd9fe87c4c9f407333e13d3e  deep-alias-native-cli.log
```
