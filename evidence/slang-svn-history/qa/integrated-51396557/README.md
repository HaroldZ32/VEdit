# Exact Qt app verification for 51396557

App SHA-256 `51396557641914158dbcc719811dbd7e3ed311b614a1f9acbe8ee69b82306d9f`. The matching release FFI archive SHA-256 was `9c93d0cd615975f5560a200d0c465757c25f71c751249e84e3a59342115485bf`. The checkout HEAD when those artifacts were copied was `d02841fe56b7bf310522e5f1abbb244f36217e34`. The copied app incorporates the T2 and T13 language changes. The pinned Qt image and packaged slang-server version and hash are in the [environment record](../../environment/README.md).

| Workload | Observed behavior |
| --- | --- |
| Linked 65-file filelist, 10,500 declarations in each of 62 generated inputs, protocol captured | The settled session opened only `top.sv` and sent 1,578 bytes of document-open payload. Build configuration took 13,409.27 ms. Outline responded in 39.28 ms with one result. The intended missing-module diagnostic was present. Normal exit. |
| Same linked filelist, real packaged server connected directly | Normal exit at t+39 s for a 38 s hold. The Qt main thread was idle in poll at t+32. Earlier samples captured five seconds of accumulated main-thread CPU. |
| Standalone with 7,417 unrelated files | Isolated server root, 2.73 ms initialize, one active document open, 0.65 ms outline response and normal exit. |
| Three-file project control | Both sessions opened one document and returned the active outline. Normal exit. |
| Native X11 standalone | F12 navigated from `active.sv` to `probe_child.sv`. Typing `qqq` into the target sent `didChange` and displayed `expected a declaration name` in Outline. Undo restored clean state and the app exited 0. |
| Native X11 filelist | F12 navigated from `top.sv` to `leaf.sv`. The deliberate unsaved `qqq` produced the slang syntax error for `leaf.sv`. The filelist displayed the imported include path and `PROBE_WIDTH=8`. Undo restored clean state and the app exited 0. |
| Exact app C ABI smoke | `FFI-ABI-SELFTEST ok=1 checks=20 failures=0`. |

Both edited fixture files retained their original disk hashes after the interaction runs. The stored wire events include actual navigation destinations and diagnostic targets. [Wire timings](native-wire-summary.log) · [Direct thread samples](direct-thread-samples.log) · [C ABI output](ffi-abi-smoke.log) · [Standalone screenshot](x11-standalone-unsaved.png) · [Project screenshot](x11-project-unsaved.png)

The standalone baseline verified the recursive traversal but did not cross the reported 10 s startup deadline on this machine. The linked project baseline reproduced native outline starvation, and a direct queued protocol probe hit the 15 s `documentSymbol` deadline. The production comparison here used synthetic fixtures under the same two-CPU, 3 GiB bounds, with the packaged server and no private user data. [Baseline and threshold details](../../baseline/README.md)

## Reproduce

Use the [checkout-local load recipe](../../reproduce/README.md) with the frozen `51396557` app. Run the linked threshold with a 38,000 ms hold, standalone stress with a 13,000 ms hold, and the small project control with a 3,500 ms hold. `VEDIT_REPRO_DIRECT=1 VEDIT_REPRO_MARGIN_S=22` reproduces the direct-server process bound. The separate X11 evidence used Xvfb and XTest to deliver keyboard and mouse events to the focused editor.

```sh
QT_QPA_PLATFORM=offscreen "$app" --selfcheck-ffi /vedit-build/crates/vd-ffi/tests/fixtures/project
```

For the four frozen focused test binaries, reuse fresh writable `HOME` and `XDG_RUNTIME_DIR`, set `QT_QPA_PLATFORM=offscreen` and `VEDIT_NO_ENV_AUTOCAPTURE=1`, and run the following in the pinned image. The module-closure control uses the same tools and takes the Slang CLI as its positional argument.

```sh
export VEDIT_SLANG_SERVER=/vedit-build/packaging/runtime/out/slang-server-cache/extract/slang-server
export VEDIT_SLANG=/vedit-build/build/slang/out/slang
export VEDIT_VERIBLE_LS=/vedit-build/.mpd/recon/verible/bin/verible-verilog-ls
export VEDIT_VERIBLE_BIN_DIR=/vedit-build/.mpd/recon/verible/bin
for test in vedit-filelist-authority-e2e vedit-realtime-context-e2e \
            vedit-realtime-depth-switch-e2e vedit-slang-build-context-e2e; do
  timeout --kill-after=2s 50s "/qa/final-51396557/tests/$test"
done
timeout --kill-after=2s 50s /qa/final-51396557/tests/vedit-module-closure-e2e "$VEDIT_SLANG"
```

All five focused binaries exited 0. `vedit-realtime-depth-switch-e2e` intentionally skipped the real-catalog assertion because that executable has no module-tree holder. The module-closure executable exercised the real catalog and direct-child closure. It reported 81 checks, zero failures and one skip for the Rust-side generated build-file content, which its Qt surface does not expose. The separate real-server build-context executable reported 11 checks and zero skips. [Focused output](focused-suite.log) · [Real module closure](module-closure.log)
