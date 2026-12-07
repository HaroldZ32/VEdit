# Current-buffer Outline with a failed Slang library alias

Baseline `ad9581e6132a927799a602704787d3904738bb4b` in `.mpd/trace-outline-checkout`. The earlier independent review reproduced the regression with an unsaved parameter edit. [Previous review](../deep-alias.md) · [Acceptance](../../../../trace-outline-verification-20261207.md)

The pinned Qt fixture imports an ordered filelist whose saved catalog has `active.sv → child.sv → leaf.sv`. Slang's ordered macro snapshot for the leaf alias exits 23. The saved active module passes `USE_LEAF=1`. With the fault still active, the test changes the parameter to 0 without saving and observes a renamed module and changed missing-module diagnostic. It then re-enables the generate branch while the fault is still active and finally removes the fault and edits again. An unrelated imported file exercises the same partial library.

| Check | Observed result |
| --- | --- |
| Pre-fix Qt reproduction | CTest exited 8 in 9.48 s. `MACRO-LEAF-DISABLED live=0 saved_leaf=1 fault=1` showed the renamed symbol and zero issue rows. The status read `Source outline only (project diagnostics unavailable)`. [Raw log](red.log) |
| Pinned Slang control | With the alias absent, `USE_LEAF=1` reported `unknown module 'leaf'` in `child.sv` and both genuine active-file errors. `USE_LEAF=0` reported only the two active-file errors. Restoring the alias recovered the leaf-dependent `element 9 of 'logic[7:0]'` error. All three invocations exited 1 for reported errors. The comparison exited 0. [Raw log](slang-control.log) |
| Fixed Qt Outline | The unrelated file still reported `unrelated_missing`. The enabled and disabled buffers both kept the local index and missing-module errors. The unsaved disabled phase logged `live=1 saved_leaf=1 fault=1` and reported `still_missing`, which marked the fresh buffer. After re-enabling, the fixture kept the genuine rows while lookup was partial. Removing the fault cleared the warning and restored the leaf-dependent index error with primary inputs `{child, active}`. The 11 affected CTests passed with no skips in 49.30 s, exit 0. [Raw log](green.log#L1011) |
| Native Qt/X11 | The same leaf fixture rendered the current Outline and kept the active issue rows with xcb on Xvfb. The disabled, re-enabled, and recovered states all passed, exit 0. [Raw log](xcb.log) |
| Chinese translation | Pinned `lrelease` compiled 1,937 finished entries with zero unfinished, exit 0. [Raw log](translation.log) |

The project Slang session requests diagnostics only for the active file. In the control, Slang attaches the missing-leaf error to `child.sv`. The Outline keeps current-buffer symbols and the backend's active-file diagnostics when a macro-prepared library alias is skipped. Its status warns the user that diagnostics may be incomplete, including when an omitted alias is unused by the current buffer. Diagnostics that depend on an omitted definition can be missing or differ from the full project result. A failure preparing a primary input's macros still uses the source-only outline. The patch adds no extra compilation or elaboration. Verification used representative HDL, and the user's project was unavailable.

## Re-run in pinned Qt

Use image `sha256:eef5d09cf639998ef7d3834fc8f9d41e71f1f947be1afa2f673e14b07fca1050` with networking disabled. Mount the checkout read-only at `/vedit-build`, with `target/outline-debug/qt` writable at the same path inside the container. Run from `/vedit-build` as the image's default user.

```sh
export VEDIT_SLANG=/vedit-build/target/outline-debug/bin/slang
export VEDIT_SLANG_SERVER=/vedit-build/target/outline-debug/bin/slang-server
export VEDIT_VERIBLE_LS=/vedit-build/target/outline-debug/bin/verible-verilog-ls
cmake --build target/outline-debug/qt --parallel 4 --target \
  vedit-realtime-context-e2e vedit-realtime-depth-switch-e2e \
  vedit-workspace-diagnostics-selftest vedit-module-closure-e2e vedit-slang-build-context-e2e
ctest --test-dir target/outline-debug/qt --no-tests=error -V \
  -R '^vedit-(realtime-.*|reparse-fallback-e2e|workspace-diagnostics-selftest|module-closure-e2e|slang-build-context-e2e)$'
/usr/lib/qt6/bin/lrelease translations/vedit_zh_CN.ts -qm /tmp/vedit_zh_CN.qm
```

For the pre-fix run, compile the leaf fixture against the baseline and use `-R '^vedit-realtime-ordered-macro-leaf-failure-e2e$'`. The red fixture still checked the old enabled source-only behavior before reaching the new disabled assertion. For the CLI control, write the test's enabled and disabled top-level buffers to separate files. With `child.sv` next to them, run `slang --single-unit --top active_outline --libext .sv -y "$lib" "$child" "$top"` for each input while the library directory is empty. Then add `leaf.sv` to that library with `ORDERED_WIDTH` set to 8 and rerun the enabled top.

For native Qt, start `Xvfb -displayfd 3 -screen 0 1280x900x24 -nolisten tcp` with file descriptor 3 redirected to a temporary file. Use the reported display number in `DISPLAY`, set `QT_QPA_PLATFORM=xcb` and `VEDIT_NO_ENV_AUTOCAPTURE=1`, then run `timeout 25s target/outline-debug/qt/src/app/workspace-lane-diagnostics/vedit-realtime-context-e2e --ordered-macro-leaf-failure`. The initial `xvfb-run` wrapper stalled before it launched the test and was stopped with exit 137. The explicit display invocation completed with exit 0.

## Build fingerprints

```text
5fa0177a0bf0d37733038bac2082879bbc2ddce2dfb606ddc79fcabe2578d5b0  git diff --binary
689e95fefa84c2a7c04508298ff09dbf21dedd283e479387df06f6e208c81c37  vedit-realtime-context-e2e
63cb60a05f6ca57f648b8e2ef6de61ee0a3132c1c9d481f831dba52388832252  slang
731727399ba3e83c8c33d7d3f0043b5555e847822422efa866173f2a77399a35  slang-server
07bf6b456dae27815cc1d6f9952beb232a5d4b3242c5e11a417028b64e67b845  verible-verilog-ls
037dadd0b0b16674f682d9fd5c32a643818270600f9d96c3fd6f7eeee97c4ebf  red.log
e37ad309703ffd10654f75d12cbc1831042bfe4e0caa4aed4747f2f41e85dd5b  green.log
c3a85fa0a41da382ea66276e61b5359a4058c5410461b33714d9948e8a41a968  slang-control.log
387e192887d7414f86acdd731ac20ba97fce902f56685d7cc6e27b36c8118453  translation.log
c67ac0268b0b75fa8f3ede4918056e88a2907cbb0bb3bf1aa8e5a1290277e669  xcb.log
```
