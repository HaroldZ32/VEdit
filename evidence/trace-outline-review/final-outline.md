# Final Outline recovery and scale review (T6)

**PASS** on `cf44fa269cefab5d963e569cb932f257abc31849`. The reviewer ran the final Qt regression binary with SHA-256 `64002d01dee64babf82aa607e0ab99a31d51d29bf03dac381ce087dbd8404e15` in the pinned Qt 6.10.2 and KF6 6.24.0 image. The run used Slang CLI `12.1.0+0`, `slang-server 0.3.1+2ad996f-vedit.9ca1b597c400` and Verible `v0.0-4298-g085eef05`. The commands and binary hashes are recorded in the [CTest log](final-outline-ctest.log).

| Check | Observed behavior |
|---|---|
| Normal providers, 1.35 s | The imported filelist retained provider order. The five symbols were `active_outline`, `ordered_payload`, `sink`, `genuinely_missing`, and `u_missing`. The status reported four diagnostics for the saved `active.sv`. |
| Degraded and recovered, 2.80 s offscreen and 2.93 s on X11 including container startup | The fixture wrapper returned exit 23 only for the macro provider command and routed other invocations to real Slang. The actual panel showed `Source outline only (project diagnostics unavailable)` and the exit code and error message. It showed `active_outline` on line 1, then `edited_outline` after an unsaved edit. The issue model held zero rows, and the panel hid both diagnostic counts and the clean empty-state message. |
| Recovery within the same session | After the failure ended, another edit restored all five symbols, with `edited_outline` as the module name, and cleared the fallback reason. The status identified the unsaved editor buffer. The Issues section again showed the index-8 error for `logic[7:0]`, the genuinely missing module, the unassigned `ordered_payload` and unused `sink`. The check also rejected any `unknown macro` issue. |
| Scale, 1.34 s | The realtime macro scope handled 8,200 providers totaling 2,458,893 bytes of provider paths. A relative include directory containing spaces, apostrophes and a literal `$` supplied the final `SCALE_WIDTH=8200`. The scope reported success with an empty error. |

The focused CTest command exited 0 with three passed and zero skipped. A direct X11 run of `--ordered-macro-failure` also exited 0. Separately, the real pinned Slang CLI reported a missing provider as `No such file or directory` and exited 1. The Qt run used the controllable child exit so the same session could be tested before and after recovery. The scale measurement covers the realtime macro scope. The visible Qt models were verified on the three-file fixture. Coverage is limited to the reviewed build and synthetic fixtures. [CTest log](final-outline-ctest.log) · [X11 log](final-outline-xcb.log) · [Native CLI control](final-outline-native-cli.log)

## Commands

From the nested checkout, run in the pinned image `sha256:eef5d09cf639998ef7d3834fc8f9d41e71f1f947be1afa2f673e14b07fca1050` with the checkout mounted read-only at `/vedit-build` and a temporary mount at `/vedit-build/target/outline-debug/qt/Testing` for CTest output.

```bash
export VEDIT_SLANG=/vedit-build/target/outline-debug/bin/slang
export VEDIT_SLANG_SERVER=/vedit-build/target/outline-debug/bin/slang-server
export VEDIT_VERIBLE_LS=/vedit-build/target/outline-debug/bin/verible-verilog-ls
ctest --test-dir target/outline-debug/qt --no-tests=error -V \
  -R '^vedit-realtime-ordered-macro-(providers|failure|scale)-e2e$'
```

For the X11 run, use the same three environment variables. Start `Xvfb -displayfd 1 -screen 0 1280x900x24 -nolisten tcp`, then use its emitted display number for `DISPLAY`.

```bash
QT_QPA_PLATFORM=xcb VEDIT_NO_ENV_AUTOCAPTURE=1 \
  target/outline-debug/qt/src/app/workspace-lane-diagnostics/vedit-realtime-context-e2e \
  --ordered-macro-failure
```
