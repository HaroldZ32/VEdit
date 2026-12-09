# Preserve the independent partial catalog

The follow-up starts at `222ea131b`. In the real-Slang regression, `top` references a missing module and defines a macro that suppresses an unrelated guarded root only in the ordered mode. Both elaborations report a compiler error and write an AST. The baseline adopts the ordered AST and returns only `top`. The repaired code keeps `guarded` and `top` from the independent AST and displays `unknown module 'missing_dependency'` with the partial hierarchy advisory. [Failing regression](partial-red.log) · [Passing catalog suite](partial-green.log)

A clean independent catalog remains authoritative. After an independent diagnostic exit, a clean ordered retry can supply a validated replacement. If the ordered retry also reports a compiler error, VEdit parses the independent AST first and skips parsing the ordered AST when the primary result is usable. If independent output is unusable, a valid ordered partial AST can supply the hierarchy with the selected compiler diagnostic and the partial advisory. When neither output is usable, VEdit reports the independent failure. Duplicate-definition diagnostics retain their existing more specific messages. Both invocations share the existing time budget and cancellation flag.

## Nested filelist import controls

The C ABI probe called `vd_project_expand_v2` on `top.f`, which included `lists/level1.f` and then `level2/sources.f`. The deepest filelist listed the same three sources in all cases. The named top was `top` in the clean controls. Slang 12.1.0+0 received the expanded sources from the same `vd_catalog_start_v2` entry used by Qt.

| Case | Slang exit sequence | Result |
| --- | --- | --- |
| `macros.sv` defines `ENABLE_EDGE` and a later source guards `leaf u_leaf()` with it | `0` | `top` alone in the selected hierarchy. `leaf` is outside the selected top. |
| The deepest filelist also declares `+define+ENABLE_EDGE=1` | `0` | `top.u_leaf` appears at `rtl/top.sv` line 3, column 6. `rtl/leaf.sv` is in the reachable set. |
| Unresolved `missing_dependency` and a cross-file guard around `leaf`, Auto top | `1, 1` | Both `leaf` and `top` are published, with the compiler diagnostic and partial hierarchy advisory. |

The [raw probe output](partial-import-controls.log) records the sources, defines, hierarchy, source positions, reachability and diagnostic from the repaired archive. The catalog suite also checks the two successful compilation modes against real Slang and validates fallback precedence with simulated outputs and distinct compiler diagnostics. The independent reviewer measured 20 modules and 19 edges with two diagnostic exits on a second nested fixture. The first candidate before this correction returned 12 modules and 11 edges. The repaired result reports the independent compilation's `qa_absent` diagnostic.

## Rebuilt product

The three affected Rust crates passed 548 tests with five explicitly ignored. Strict Clippy, `cargo fmt --all -- --check`, and `git diff --check` passed. [Full Rust suite](partial-rust-suite.log) · [Clippy](partial-clippy.log)

The candidate `target/qt6-build/src/app/vedit-app` SHA-256 is `57b7d6f8e56623e34ab40cb782d2e1dfda8f04fc1b4ff67e9463a3e11b6a30d6`. Its Rust archive SHA-256 is `8864ec006f1ea773a680b85a194a5fae71584b1343f34e7f6eb5a54aa1b27c69`. The native ABI, filelist open, catalog and module-closure tests all passed in the same Qt6/KF6 build image used for the first candidate. [Rust release build](partial-qt-rust-build.log) · [Qt link](partial-qt-build.log) · [Qt CTest](partial-qt-ctest.log)
