# Use the catalog macro scope when resolving child modules

The candidate at `9c2bd38` imported the nested filelists and reported the correct module tree and direct child owners. Opening the parent still produced `unknown module 'guarded_left'` and `unknown module 'guarded_right'`. Realtime Slang already received the parent and both child sources. The failure appeared because the ordered macro snapshots used by its generated child compilation units redefined the earlier file's local guard. The independent catalog had compiled those children without that inherited guard. [Native regression before the fix](realtime-red.log)

The catalog now reports whether Slang successfully elaborated its selected AST with separate compilation units. The result passes through `vd_catalog_poll_v4` as an optional byte. Earlier poll functions and C ABI layouts remain compatible. Qt publishes the flag with the same scope revision as the corresponding module owners and closure. Realtime Slang preserves separate macro scope for that successful snapshot, using source files directly both in the immediate compilation and in its private on-demand library. The existing ordered macro recovery remains available for ordered and compiler-diagnostic results, and for projects that have no current successful catalog. Explicit project macros, includes and libraries still enter the Slang build context. The signal index, project lint and manual saved-source reparse keep their own build paths.

## Verification

The automated Qt regression imports a three-level filelist with four sources, a nested `+define+USE_CONFIGURED_PORT` and a nested include directory. It asserts that the catalog lists the parent and both children, opens the parent and changes two port references in the unsaved buffer. After the fix, Slang diagnoses `misspelled_left` and `misspelled_right` on their respective instantiation lines and identifies each child's real `configured_port` defined through the nested include and project macro. The disk source stays byte-identical. [Native regression after the fix](realtime-green.log)

The targeted Qt run passed all 13 tests, including the existing hierarchy, depth switch, filelist, catalog, ABI, ordered macro providers, macro failure, required leaf failure, macro scale and reparse controls. The independent Xvfb replay used the repaired executable in the existing AppDir runtime. It imported 19 primary files and 20 modules from the guarded nested fixture, selected `qa_nested_0006`, and rendered both invalid-port errors at lines 2 and 3, column 34. The parent source checksum remained unchanged and the application exited 0. [Qt checks](realtime-qt-ctest.log) · [Guarded fixture and replay instructions](../large-catalog-parity/review/9c2bd38.md#guarded-diagnostics-reproduction)

## Rust and ABI checks

The `vd-deeplint`, `vd-ffi` and `vd-lsp` run passed 504 tests and ignored five. A parallel Verible timeout fixture failed while spawning its generated shell script. All eight tests in that target passed when rerun serially, including the timeout and child-reaping check. Strict Clippy, Rust formatting and `git diff --check` passed. The installed stable toolchain has no Miri component. The ready result of the new ABI call was exercised through the native Qt catalog import. [Rust suites](realtime-rust-tests.log) · [Serial Verible recheck](realtime-verible-recheck.log) · [Clippy](realtime-clippy.log)

## Build identity

- `target/qt6-build/src/app/vedit-app` SHA-256 `1465d8e47474e0ed3893a4123174164e07a1d922e9cb334d61351f6af0981803`
- `target/qt-rust/release/libvd_ffi.a` SHA-256 `47c574c8eb6febae2f2ee260e95703ab38a36f623732983c04fdb54b61109546`
- Qt image `vedit-qt6-build:vepk-candidate-20261205`, ID `sha256:eef5d09cf639998ef7d3834fc8f9d41e71f1f947be1afa2f673e14b07fca1050`

[Rust release archive build](realtime-rust-build.log) · [Qt application build](realtime-qt-build.log)
