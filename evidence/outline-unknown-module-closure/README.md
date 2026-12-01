# Outline `unknown module` vs Module Tree Closure Fix Verification

Base `dev` commit: `cb30ef2` (`Merge pull request #35 from HaroldZ32/chore/sync-v0.5.2-to-dev`).
Raw verification log: [checks.log](checks.log).

## Scope & Acceptance Summary

1. **Dirty-buffer edit guard & preprocessor-aware instantiation scanner (`realtime_module_references`, `collectBufferClosure`)**
   - Added `scanModuleReferences` combining `tree_sitter_verilog` CST queries with an $O(N)$ directive-transparent lexical scanner (`ifdef`/`else`/`endif` inside port/parameter lists, `#PARAM`, multi-instance chains) and `protectedOwners` retention for mid-keystroke incomplete edits.
   - Verified in `vedit-realtime-context-e2e`:
     - `DIRTY-SYNTAX-KEPT-CHILD pass=1`: syntax-broken dirty buffer keeps `original.sv` in `fileSetReport().files` and reports real syntax diagnostics without false `unknown module 'original'`.
     - `IFDEF-PORTS-CHILD pass=1`: instantiation with `` `ifdef ``/`` `else ``/`` `endif `` inside port connections pulls `alternate.sv` into `fileSetReport().files` with zero `unknown module 'alternate'`.

2. **Parameterized module multi-specialization child edge merge (`crates/vd-deeplint/src/catalog.rs`)**
   - Merged child instances across all `InstanceBody` specializations sharing the adopted `Definition` address while deduplicating shared instantiation sites and avoiding false `duplicate_modules` entries.
   - Verified in `crates/vd-deeplint/tests/catalog.rs`:
     - `multiple_specializations_of_a_parameterized_module_merge_their_child_edges ... ok` (`45 passed; 0 failed`).

3. **Slang LSP `reparse()` isolation & zero-delay scope wakeup (`diagnostics_controller.cpp`, `diagnostics_integration.cpp`, `module_tree_integration.cpp`)**
   - Prevented `DiagnosticsController::reparse()` from running un-scoped single-file CLI `startLints()` when `LspBackendKind::Slang` starts cleanly, while preserving dual-backend `A3c` behavior for `Verible`.
   - Installed `QEvent::DynamicPropertyChange` wakeup on `ApplicationShell` so `ActiveFileWatcher` re-evaluates closure immediately upon `vedit.moduleTree.scopeRevision` / `vedit.diagnostics.projectFilesRevision` updates.
   - Verified in `vedit-workspace-diagnostics-selftest`:
     - `reparse.slang-lsp-skips-single-file-cli-lint` (`linted=0 requested=0`), `reparse.slang-lsp-reaches-ready`, `VE-DIAGNOSTICS-SELFTEST checks=204 failures=0`.

4. **Leaf-file symlink normalization (`catalog.rs`, `realtime_file_scope.h`)**
   - Preserved `.f` lexical path spelling in `compiler_include_units` (`a_symlinked_compilation_unit_keeps_the_file_set_spelling ... ok`).
   - Added bidirectional leaf-symlink resolution in `GoldenFileSet`, `isGoldenFile`, `closureFilesFor`, and `closureInputs` (`g1a.leaf-symlink-*` checks pass; `vedit-module-tree-selftest` `canonicalPathCalls` bound preserved).

## Build & Gate Summary

- `cargo fmt --all -- --check`: exit `0`
- `cargo clippy --offline -p vd-deeplint -p vd-lsp -p vd-ffi --all-targets -- -D warnings`: exit `0`
- `cargo test --offline -p vd-deeplint --test catalog`: `45 passed; 0 failed; 3 ignored`
- `cargo test --offline -p vd-deeplint -p vd-lsp -p vd-ffi --lib`: `124 + 41 + 88 passed; 0 failed`
- `vedit-build:local` `cargo build --locked --offline -p vd-ffi --release`: exit `0`
- `vedit-qt6-build:local` `scripts/build-qt-in-container.sh --no-tests` (`557/557` targets, `-Wall -Wextra -Wpedantic -Werror`): exit `0`
- `vedit-qt6-build:local` `ctest` across all 18 diagnostics & module-tree suites: `18/18 passed (0 failed)`.
