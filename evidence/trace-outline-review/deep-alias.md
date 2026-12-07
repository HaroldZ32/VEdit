# Deep alias repair review

**Request changes.** The five requested CTests passed, including the required leaf and the unrelated imported file. A separate Qt probe demonstrated a high-severity regression within the same requirement. An unsaved edit can make a previously required leaf unnecessary while the Outline still suppresses every genuine diagnostic for the active buffer. The previous acceptance requires project semantics and genuine diagnostics to be preserved. [Acceptance](../../../trace-outline-verification-20261207.md) · [Previous review](final-outline.md) · [Writer's repair report](../outline-ordered-macro-providers/deep-alias-repair.md)

## High — An inactive deep dependency suppresses live diagnostics

`src/workspace/diagnostics/project_realtime_context.h` (`ProjectRealtimeContext::dependencyMacroError`) treats a path reachable in the saved file-level catalog as required. `src/workspace/diagnostics/diagnostics_integration.cpp` (`ActiveFileWatcher::analyze`, `finishAnalysis`) uses the buffer to choose primary files and the saved catalog to walk below them. Changing a parameter value keeps `child.sv` primary, so the saved `child.sv` → `leaf.sv` edge still triggers fallback even after the active buffer disables that generate branch. Scope the failure decision to dependencies needed by the current elaboration and retain a parameter-edit regression check.

The temporary probe used `orderedMacroProviderOutline` from `src/workspace/diagnostics/selftests/realtime_context_e2e.cpp` and the same final diagnostics libraries. It gave `child` a `USE_LEAF` parameter and instantiated `leaf` only inside `if (USE_LEAF)`. The saved active file instantiates `child #(.USE_LEAF(1))`. The probe kept genuine active-file diagnostics from a local `logic[7:0]` index and a `genuinely_missing` instance. With the leaf-only macro query still failing with exit 23, it made an unsaved edit to `child #(.USE_LEAF(0))` and renamed the active module to verify the panel received the edit. The panel printed `PARAMETER-EDIT updated=1 live=0` and showed the macro failure with `rows=[]`. Removing the fault restored both genuine diagnostics in the same disabled buffer. The observation probe exited 0.

The pinned Slang CLI control used `slang --single-unit --libext .sv -y "$empty_library" "$child" "$active"` with the same HDL and no leaf alias. The enabled form reported `unknown module 'leaf'` and both genuine diagnostics. The disabled form reported the out-of-bounds index and `genuinely_missing` only. The CLI exited 1 in both forms for its genuine diagnostics. The comparison command exited 0.

## Requested regression run

The nested checkout began at `a202598fb98d78a9120432993827db13a0ccc827` with the patch present. The patch was committed by another agent before the run as `ad9581e6132a927799a602704787d3904738bb4b`. The independent run verified that commit. The diagnostics diff against `a202598` hashed to `4a2bf5bb03747b71cdd30c2c69e07b62b4aecd6c8a1e59a982609eca0ffbac5c`. The test executable `vedit-realtime-context-e2e` hashed to `f55183bd64da9963be3d1fed84cdaa70e64e0ed1c7458f093a46220b1adf5599` and matched the writer's build. Ninja reported `no work to do`.

Run from the nested checkout in image `sha256:eef5d09cf639998ef7d3834fc8f9d41e71f1f947be1afa2f673e14b07fca1050` with networking disabled, the checkout mounted read-only at `/vedit-build`, and `target/outline-debug/qt/Testing` on tmpfs. The Qt image and tool SHA-256 values match the [previous run](final-outline-ctest.log).

```bash
export VEDIT_SLANG=/vedit-build/target/outline-debug/bin/slang
export VEDIT_SLANG_SERVER=/vedit-build/target/outline-debug/bin/slang-server
export VEDIT_VERIBLE_LS=/vedit-build/target/outline-debug/bin/verible-verilog-ls
ninja -C target/outline-debug/qt -n vedit-realtime-context-e2e
timeout 90s ctest --test-dir target/outline-debug/qt --no-tests=error -V \
  -R '^vedit-realtime-(context|ordered-macro-(providers|failure|leaf-failure|scale))-e2e$'
```

CTest exited 0 with five passed, zero skipped and 30.29 s elapsed.

| Case | Observed behavior |
|---|---|
| Normal, 1.58 s | Five expected Outline rows with four genuine diagnostics, including index 8 for `logic[7:0]` and `genuinely_missing`. |
| Active failure, 2.50 s | Exit 23 produced a source-only outline and empty Issues. An unsaved rename appeared during the fault. Another edit restored diagnostics after the fault cleared. |
| Deep leaf, 3.40 s | The unrelated document retained `unrelated_missing`. The document requiring the leaf showed a source-only outline and hid diagnostic counts. An unsaved rename appeared during the fault. After recovery the test confirmed the primary set was `{child, active}` and both genuine diagnostics returned. |
| Scale, 1.35 s | 8,200 providers covering 2,458,893 bytes of paths produced `SCALE_WIDTH=8200` and no error. |
| Existing skipped libraries, 21.45 s | An oversized alias stayed isolated while unrelated diagnostics remained live. When all aliases were skipped, the panel reported the project library was unavailable. |

The temporary Qt probe compiled only a modified fixture in container scratch space. It took the compile and link arguments for `vedit-realtime-context-e2e` from `ninja -t commands`, used the final build's existing libraries, and ran `probe --ordered-macro-leaf-failure` offscreen with the same tools. Its first link hit Ninja's dependency output in the read-only mount. Omitting that output flag resolved it. The container discarded its scratch files on exit.

## Declined to judge

- Other graph shapes, including package and interface resolution and symlink spelling, lacked a case in the requested fixtures or the parameter probe.
- Broader suites, packaged-app runs and X11 were outside this rerun. The reviewed inputs were the acceptance and repair evidence, the focused test and CTest wiring, and the affected context, watcher and catalog code paths. The user's HDL project was unavailable.
