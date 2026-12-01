# Slang realtime session verification

The baseline was `2a620f5dd97c5ea5d5430a45469034d0e4be0caf`. The Rust regressions used the actual packaged slang-server 0.3.1+ with SHA-256 `134f4d0b495bb271bf701b109346ee0b28a348da4388cc408e0b85c191b66459`. The separate slang CLI was 12.1.0+0. The user’s screenshots show a 7,417-file crawl, the 10 s initialize deadline, and an outline request exceeding its 15 s deadline. The fixtures here are synthetic.

## Results

| Case | Baseline | Working tree |
| --- | --- | --- |
| Standalone, 7,417 generated HDL files plus a decoy in a nested directory | A definition request jumped to the unrelated nested decoy. | The same request returned no location, while the adjacent definition resolved. Ready after 50 ms. The unsaved deletion produced `expected ';'` and preserved the on-disk content. |
| Indexed project, 65 explicit inputs including 63 files with 2,000 signal declarations and assignments each | 65 of 65 files sent as editor opens. Startup took 3.1 s. | One initial editor open, 65 compiler inputs. Startup took 76 ms. The first outline with the selected macro and include arrived after 4.83 s. Navigation resolved the project child. The unsaved missing semicolon and first clean focus of a second file published current diagnostics on the same process. |
| Live peer withholding one outline reply | At 600 ms the expired request also failed the queued request and changed the whole session to Failed. | The expired request failed. Queued and subsequent outline requests completed on the same PID with zero restarts. |
| Indexed peer configuring a build for longer than the interactive budget | `setBuildFile` used the interactive deadline. | With 600 ms for requests and 2 s for the build, a 900 ms build was acknowledged. After a later build timed out, a queued edit reached the peer while the session stayed Failed. A new, acknowledged build recovered on the same PID. |
| Real Qt editor with 65 linked files and 10,500 declarations per generated child | The pinned server exceeded the 15 s outline deadline on the queued wire reproduction. At 9,000 declarations the native baseline did not send an outline request from the settled project session during the 24 s hold. | Candidate `cc2eb53957ea91b1ee31e1d82593c505062a19bec3684cc7fdd5ba78447ab019` opened one active file. Initialize replied in 165 ms, build in 13.31 s and outline in 40 ms. The missing-module diagnostic arrived and the app exited normally after the configured 38 s hold. |

Standalone startup uses a private index for nearby discovery and preserves deliberate native configuration. The project retains its full authoritative filelist index and the distinct bounded compilation inputs in caller order. Only the active editor sends `didOpen` at indexed startup. Snapshot requests for other compilation inputs use existing server publications. Indexed startup allows 30 s for initialization and 45 s for build configuration or re-elaboration. The interactive request deadline stays 15 s. An expired ordinary Slang request stays local to its ticket while the child transport is live. Qt samples the acknowledged build state separately from protocol readiness.

GDB found an intermediate build's main thread repeatedly compacting the diagnostics list through `QList<DiagnosticEntry>::removeAt`. The server and Rust worker were idle while the GUI processed a snapshot with 549,004 diagnostics. The fix replaces a file's prior rows in one pass, retains those rows directly and yields between collection batches. Per-file updates publish a delta, so each partial batch no longer rebuilds the full diagnostics view. [Baseline wire and Qt measurements](../baseline/README.md) · [Qt main-thread diagnosis](../close-ac01b240/README.md) · [Revised stress run](../qa/threshold-candidate-cc2eb539.log)

A workspace-switch wire trace showed the loose session receiving six documents from previous tabs and compiling those inputs before the definition request. Loose Slang now reuses tabs in the active document's directory and excludes outside tabs. This preserves adjacent navigation after a workspace switch and same-directory tab reuse. [Loose switch baseline](loose-switch-red.log) · [Switch wire trace](loose-switch-red-wire.jsonl)

A direct wire control compared the same packaged server with and without those input choices. At 7,417 nested files with 600 declarations and assignments per file, recursive discovery indexed 7,418 files and initialization took 569 ms. Exact-path discovery indexed one file and initialization took 2 ms. On 65 inputs with 3,500 declarations and assignments per generated file, the Explore-mode burst ran 65 shallow analyses and delayed `documentSymbol` by 3.51 s. With the same index, an explicit build took 2.92 s, followed by one `didOpen` and a 1 ms `documentSymbol` reply. This workstation did not reproduce a 10 s standalone startup timeout at the reported file count. The Rust live-peer regression explicitly crossed its configured request deadline.

## Test commands

The pinned Qt build produced app SHA-256 `51396557641914158dbcc719811dbd7e3ed311b614a1f9acbe8ee69b82306d9f` and FFI archive SHA-256 `9c93d0cd615975f5560a200d0c465757c25f71c751249e84e3a59342115485bf`. The app includes the standalone native-configuration changes as well as the indexed session and GUI scheduling changes. [Build and artifact identities](qt-build.log)

```sh
export CARGO_HOME="$PWD/target/trace-cargo-home"
export VEDIT_SLANG_SERVER="$PWD/packaging/runtime/out/slang-server-cache/extract/slang-server"
export VEDIT_SLANG="$PWD/build/slang/out/slang"
cargo +stable test --locked -p vd-lsp -p vd-ffi --offline -- --nocapture
cargo +stable clippy --locked -p vd-lsp -p vd-ffi --offline --all-targets -- -D warnings
```

The Rust suites passed 228 tests, including the real packaged server. Formatting, Clippy and `git diff --check` passed. Miri was unavailable in the installed toolchains. The logs include the baseline failures, the recovered request and the exact diagnostics. [Scope baseline](scope-red.log) · [Timeout baseline](timeout-red.log) · [Direct wire control](wire-control.log) · [Rust test output](rust.log) · [Clippy output](clippy.log)

In the pinned Qt image with the same packaged server and slang CLI, the direct `vedit-slang-build-context-e2e` executable passed all 11 checks. The focused CTest selection passed all 11 targets. It included the application FFI selfcheck, filelist authority and all variants, adjacent loose-file navigation after a project switch, and ten same-directory tab switches with exactly one session start and zero stops. The two preexisting in-test skips refer to equivalent coverage in the module-closure and Rust build-context tests. [Focused Qt output](qt-tests.log)

Run the Qt checks in the pinned image from `/vedit-build` with a fresh `HOME`, `VEDIT_NO_ENV_AUTOCAPTURE=1` and `QT_QPA_PLATFORM=offscreen`. The [environment record](../environment/README.md) gives the container and shared-build commands.

```sh
export VEDIT_SLANG_SERVER=/vedit-build/packaging/runtime/out/slang-server-cache/extract/slang-server
export VEDIT_SLANG=/vedit-build/build/slang/out/slang
export VEDIT_VERIBLE_LS=/vedit-build/.mpd/recon/verible/bin/verible-verilog-ls
target/qt6-build/src/app/workspace-lane-diagnostics/vedit-slang-build-context-e2e
ctest --test-dir target/qt6-build --output-on-failure -V \
  -R '^vedit-(filelist-authority(-verible|-config|-include|-wrapper)?-e2e|realtime-depth-switch-e2e|realtime-context-e2e|module-closure-e2e|lint-experience-selftest|workspace-diagnostics-selftest|app-ffi-abi-selftest)$'
```
