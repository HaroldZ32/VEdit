# Independent review of current-buffer Outline recovery

**Initial verdict: request changes. Medium risk.** The pinned run passed all 11 CTests in 49.32 s and reproduced the requested source-only fallback, live partial results through unsaved edits, recovery, and provider scale. With Slang CLI and server available and Verible absent, a separate run reproduced an on-demand alias failure with live diagnostics but failed the required partial-status check. [Acceptance](../../../trace-outline-verification-20261207.md) · [Independent CTest log](../../target/outline-debug/current-alias-independent.log) · [Slang-only run](../../target/outline-debug/current-alias-independent-slang-only.log)

## Finding

**Medium — Missing Verible hides the incomplete Slang result.** In `src/workspace/diagnostics/diagnostics_panel.cpp`, `DiagnosticsPanel::refreshFromController` renders the generic tool-discovery status before consulting the active document's partial-analysis reason. `ToolchainReport::missing` in `src/workspace/diagnostics/toolchain.cpp` still reports missing Verible when Slang is the live backend. With only Verible removed from tool discovery, `orderedMacroProviderOutline` in `src/workspace/diagnostics/selftests/realtime_context_e2e.cpp` exited 1 at `MACRO-UNUSED-ALIAS pass=0 catalog_chain=1`. Slang was live, one of four library aliases was skipped, and `unrelated_missing` was visible. The status branch gives readers no indication that deep diagnostics may be absent. Give the active document's partial-analysis reason priority when Slang is live and keep the unrelated tool-discovery notice available separately. [Slang-only run](../../target/outline-debug/current-alias-independent-slang-only.log)

## Observations with all three tools available

| Case | Independent observation |
|---|---|
| Ordered providers | The imported order held and five Outline rows appeared. The index-8 error on `logic[7:0]` confirmed that the later provider's width prevailed. |
| Primary macro snapshot exit 23 | The real Qt panel showed `Source outline only` with the child exit and stderr. `active_outline` became `edited_outline` on an unsaved edit. The issue list, diagnostic counts and clean empty state were hidden. Recovery brought back five symbols and four diagnostics. |
| On-demand leaf alias exit 23 | The panel showed `Diagnostics may be incomplete` with the exit and stderr. Live symbols and the genuine local index-8 and missing-module diagnostics remained visible. The unrelated open file also kept its own genuine diagnostic. |
| Unsaved `1 → 0 → 1` | The disabled buffer had `disabled_outline`, the local index-8 error and `still_missing` while the fault marker and the saved catalog edge remained. Re-enabling gave `edited_outline` and kept the local index-8 and missing-module diagnostics. The deep index-9 diagnostic stayed unavailable during the fault. |
| Recovery and scope | Another edit after lifting the fault cleared the warning, retained the local diagnostics, and restored the deep index-9 diagnostic. The ordered primary set was exactly `child.sv`, `active.sv`. `ProjectRealtimeContext::scope` still sorts by filelist order. `ActiveFileWatcher::analyze` and `finishAnalysis` still use the active revision and direct children, with the existing active-file cap and Verible file ceilings. |
| Scale | 8,200 providers and 2,458,893 bytes of paths produced `SCALE_WIDTH=8200` with an empty error. |

## Reproduction and bounds

The worktree was based on `ad9581e6132a927799a602704787d3904738bb4b`. The product diff covering `src/workspace/diagnostics`, `docs/USER_GUIDE.md` and `translations/vedit_zh_CN.ts` had SHA-256 `5fa0177a0bf0d37733038bac2082879bbc2ddce2dfb606ddc79fcabe2578d5b0` and passed `git diff --check`. The Qt regression binary had SHA-256 `689e95fefa84c2a7c04508298ff09dbf21dedd283e479387df06f6e208c81c37`. Ninja reported `no work to do` before CTest. The container used image `sha256:eef5d09cf639998ef7d3834fc8f9d41e71f1f947be1afa2f673e14b07fca1050`, disabled networking, mounted the checkout read-only at `/vedit-build`, and put `target/outline-debug/qt/Testing` on tmpfs.

```sh
export VEDIT_SLANG=/vedit-build/target/outline-debug/bin/slang
export VEDIT_SLANG_SERVER=/vedit-build/target/outline-debug/bin/slang-server
export VEDIT_VERIBLE_LS=/vedit-build/target/outline-debug/bin/verible-verilog-ls
export VEDIT_NO_ENV_AUTOCAPTURE=1
timeout 100s ctest --test-dir target/outline-debug/qt --no-tests=error -V \
  -R '^vedit-(realtime-.*|reparse-fallback-e2e|workspace-diagnostics-selftest|module-closure-e2e|slang-build-context-e2e)$'

unset VEDIT_VERIBLE_LS VEDIT_VERIBLE_LS_DIR
QT_QPA_PLATFORM=offscreen timeout 25s \
  target/outline-debug/qt/src/app/workspace-lane-diagnostics/vedit-realtime-context-e2e \
  --ordered-macro-leaf-failure
```

The default CTest invocations skipped some nested tool-dependent checks. Direct reruns used the pinned Slang server for `vedit-slang-build-context-e2e` and passed the pinned CLI as the argument to `vedit-module-closure-e2e`. Both exited 0. The respective summaries were 11 checks with zero failures and zero skips, and 87 checks with zero failures and one skip for Rust-owned build-file contents. [Direct rerun log](../../target/outline-debug/current-alias-independent-adjacent.log)

## Declined to judge

- Long-running trace runtime was outside this Outline rerun. The earlier independent run exercised the trace action after 31 s, cancellation, and explicit deadlines. [Earlier trace verification](README.md)
- Other alias failures, package and interface cases, the user's HDL project, X11, and release packages were outside these fixtures. The review covered the affected Qt diagnostics code and focused tests, with no full-suite run or independent Rust build-file check.

## Final verdict after the status fix

**Approve. Residual risk is low within the agreed scope.** The rebuilt panel gives the active Slang partial-analysis reason priority over optional tool discovery, and the two Slang-only fault modes and normal control all exited 0. The medium finding above is resolved. [Final independent log](../../target/outline-debug/current-alias-independent-status-fix.log)

| Final test | Observed result |
|---|---|
| Slang only, `--ordered-macro-failure` | Exit 23 from the macro child produced source-derived `active_outline` and a specific reason. `edited_outline` appeared on the unsaved edit with diagnostics suppressed. Recovery restored five symbols and four diagnostics. |
| Slang only, `--ordered-macro-leaf-failure` | The unrelated file passed the partial warning and genuine diagnostic check that failed on the preceding build. The active file kept the index-8 and missing-module diagnostics through unsaved `1 → 0 → 1` while the panel showed the skipped-library warning. After removing the fault the warning cleared, the original two primary files stayed ordered, and the deep index-9 diagnostic returned among seven visible diagnostics. |
| All tools, `--ordered-macro-providers` | Five Outline symbols, four diagnostics and the normal analyzed status, including the width-8 and missing-module checks. |

The final run used the same pinned image and a read-only checkout. From `/vedit-build`, it ran the test executable above directly with each listed flag and a 25 s timeout per process. Both Verible environment variables were unset for the two failure modes. The normal control added the pinned `VEDIT_VERIBLE_LS`. Ninja reported `no work to do` for the test and product. The test executable hashed to `e89eb228b79339e2accd8d63150ed95d1189267fd97bc7e70c234029394d84cb` and `vedit-app` hashed to `93dd7d627c69f524db03ffc8a2476664429799d6814911746a2eb9969a40d476`. The source at run time was `39a42793629225bfaf48a6aa78b4f81607117399` plus the `DiagnosticsPanel::refreshFromController` patch, with diff SHA-256 `8a8c3975670b5cb176d71bb1e40ad66893a5ff9c13d83b08664f83385c9d3440`. `git diff --check` passed. The 11-test run and 8,200-provider measurement above were on the preceding binary. Source inspection confirmed that the final patch changes only panel status selection.

Declined to judge the existing missing-Verible notice that returns once the partial warning clears. The Slang-only recovery showed restored symbols and diagnostics alongside that notice. General optional-tool messaging is outside the status-priority repair.
