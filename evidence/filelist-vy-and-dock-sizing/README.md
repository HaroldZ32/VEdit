# Evidence: Filelist `-v`/`-y` Library Semantics & Dock Minimum Sizing

Branch: `feat/filelist-vy-and-dock-sizing` (base: `dev` @ `c078c2b`)

## 1. Summary of Changes

1. **Filelist `-v` (library file) and `-y` (library search directory) support with Verilog/SV semantics**
   - `crates/vd-config`: Parses `-v <file>`, `-v<file>`, `--libfile <file>`, `--libfile=<file>`, `-y <dir>`, `-y<dir>`, `--libdir <dir>`, `--libdir=<dir>` (with `$VAR`/`${VAR}`/`$(VAR)`/`~` expansion, nested `-f`/`-F` propagation, relative resolution, first-wins deduplication, and `FilelistMissing` warnings when absent) into dedicated `lib_files` / `lib_dirs` fields strictly separate from primary source `entries` / `files`.
   - `crates/vd-deeplint`: Passes `--allow-lib-module-redef` (when `-v` is present), `-v <file>`, and `-y <dir>` after primary source files across lint, hierarchy/trace, module catalog, and rename indexing. Primary source definitions always outrank `-v`/`-y`; uninstantiated `-v` modules are never treated as tops or counted in `outside_modules`; unreferenced `-y` files are never eagerly compiled; findings in `-v`/`-y` files do not pollute primary verdicts or abort whole-project lint.
   - `crates/vd-lsp`: Wires `-v` and `-y` into `LspConfig::command_args`, `build_context_text_with_libraries`, `SessionHandle::set_build_context_with_libraries`, and `slang-server`'s `indexGlobs` (`<lib_file>`, `<lib_dir>/*.v`, `<lib_dir>/*.sv`).
   - `crates/vd-ffi` & Qt6 workspace: Extends `VdProjectInfo` with `lib_files`/`lib_dirs` (preserving `vd_abi_version() == 3`), adds additive `_v2` / `_v6` FFI entry points, wires `libFiles`/`libDirs` across ProjectModel/State/Panel/Integration, Module Tree catalog, Realtime LSP & Project Lint backends, Rename, Signal Trace, and `.f` path completion.

2. **Compact left-dock minimum widths**
   - Added header-only wrapping `vedit::common::FlowLayout` (`src/common/flow_layout.h`).
   - Made `FileTreeWidget`, `ProjectPanel`, `VcsPanel`, `VcsHistoryPanel`, `SvnWorkspaces`, and `VcsTabs` wrap controls cleanly and ignore unbounded label widths horizontally, with `ProjectPanel` scrollable.

3. **Compact bottom-dock & `ApplicationShell` minimum height for `>= 1.25x` UI scaling**
   - Lowered `ApplicationShell::kProjectLintMinimumHeight` from `180` to `100` (keeping `>= 320` horizontal width contract) and clamped first-launch window size to non-offscreen `primaryScreen()->availableGeometry()`.
   - Reduced minimum heights across `ProjectPanel` (scrollable), `ModuleTreePanel` (scrollable outer container preserving 6+ visible rows at normal dock heights), `DiagnosticsPanel`, `InterfacePanel`, `ProjectLintPanel`, `SearchPanel` (starts in 2-row wide layout matching Bottom dock), and `TerminalPanel`/`TerminalWidget`.

## 2. Measured Before vs. After Dock & Shell Minimum Sizes

| Surface | Before (`w x h`) | After (`w x h`) |
|---|---:|---:|
| `dock-file-tree` (Left) | `159+ x 107` (unbounded on long folder name) | `62 x 85` |
| `dock-project` (Left) | `222 x 563` | `102 x 97` |
| `dock-vcs` (Left) | `784 x 310` | `120 x 126` |
| `dock-search` (Bottom) | `199 x 209` | `150 x 132` |
| `dock-terminal` (Bottom) | `286 x 128` | `193 x 98` |
| `project-lint` (Bottom) | `320 x 196` | `320 x 116` |
| `ApplicationShell` (default + project + `project-lint`) | `605 x 919` | `352 x 454` |
| `ApplicationShell` (default + project + `search`) | `605 x 932` | `307 x 470` |
| `ApplicationShell` (default + project + `terminal`) | `605 x 851` | `307 x 436` |
| `ApplicationShell` (all 3 left + all 3 right + `project-lint`) | `1167 x 1235` | `352 x 483` |

1920x1080 logical heights: `1.25x` = `864 px`, `1.5x` = `720 px`, `2.0x` = `540 px`. All configurations now fit well under `540 px` and enter fullscreen cleanly (`isFullScreen=1`, `geom=960x540` at `2.0x`).

## 3. Verification Runs & Logs

- **Rust format, clippy, and unit/integration tests** ([logs/01-rust-tests.log](logs/01-rust-tests.log)):
  - `cargo fmt --all -- --check`: PASS
  - `cargo clippy --locked --workspace --all-targets -- -D warnings`: PASS (0 warnings)
  - `cargo test --locked -p vd-config -p vd-deeplint -p vd-lsp -p vd-ffi -p vd-search -p vd-settings -p vd-vcs`: PASS (0 failures, including real-`slang` `library_semantics` and C ABI `library_vy`)
- **Full Rust + Qt6 build, ctest, and Xvfb smoke** (`VEDIT_SKIP_IMAGE_BUILD=1 bash scripts/build-qt.sh`):
  - `ctest` ([logs/03-qt6-ctest.log](logs/03-qt6-ctest.log)): `100% tests passed, 0 tests failed out of 102` (7 skipped where optional `svn`/`slang-server` were absent from default container PATH)
  - Xvfb smoke ([logs/04-qt6-xcb-smoke.log](logs/04-qt6-xcb-smoke.log)): `M0-SMOKE ok=1 platform=xcb qt=6.10.2 kf6=6.24.0`
- **Shipped FFI selfcheck, 1920x1080 Xvfb scaling matrix, and `slang-server` E2E** ([logs/02-xvfb-scaling-and-e2e.log](logs/02-xvfb-scaling-and-e2e.log)):
  - `vedit-app --selfcheck-ffi`: `FFI-ABI-SELFTEST ok=1 checks=20 failures=0`
  - `vedit-dock-sizing-selftest --verify-fullscreen` under `Xvfb 1920x1080` at `QT_SCALE_FACTOR=1.0`, `1.25`, `1.5`, `2.0`: `PASS: 26 check(s), 0 failure(s)` at every scale
  - `VEDIT_SLANG_SERVER=... ctest -R "vedit-realtime-context-e2e|vedit-filelist-authority-"`: `100% tests passed, 0 tests failed out of 6`
