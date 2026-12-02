# VEdit 0.6.0 workbench and About captures

Captured on 2026-12-02 (Asia/Shanghai) from the Qt6 binary built at `11bfd39693e8b56c12d7114ca0bfaa430cbb8fd9`. The candidate source snapshot was mounted read-only with the [public `signal_trace` example](../../tests/fixtures/signal_trace). This capture used the bare candidate binary with the staged tools. Release packages have separate verification.

| Input or output | Observed result |
| --- | --- |
| Qt build image | `sha256:21b17947963ee00e16e71fcdd20b4bbb051ab9ad28b988035b12262d8263790b` |
| `target/qt6-build/src/app/vedit-app` | SHA-256 `f74985749159c959eb2428f6fc255c518ddfbbb12fdb0f0ca46a7dd82c6876ce` |
| Candidate `--version` and About | `vedit-app 0.6.0`, exit 0. Help → About displayed `版本 0.6.0`. [About PNG](about.png) |
| Simplified Chinese catalogue | `target/qt6-build/src/app/translations/vedit_zh_CN.qm`, SHA-256 `8d8b9012f056d36ce2442a4db289b5db1d2f607fac8c24a8e7dfdaadf92703d2` |
| [README workbench PNG](../../docs/images/vedit-workbench.png) | RGB, 1440 × 900, 188,606 bytes. SHA-256 `16080eacaffae1ae254d1ae40ad704214dd5b6d28ae2eb22a5ef19f2aa0ab87e` |
| [About PNG](about.png) | RGB, 412 × 287, 34,725 bytes. SHA-256 `061ecc93f52a9d6d178e12c180182dcf2c6d10861ff5e1c5d937aa6956659b82` |

The workbench shows `sources.f` in the new five-tab Project dock, `top.sv` in the editor, and separate `leaf` instances `u0` and `u1` plus `io0` in the expanded Module Tree. The Interface panel lists `clk`, `a` and `b`, and Outline shows the two active-file warnings. The active pane header has the `活动` marker. Pillow decoded and verified both PNGs. The release QA reviewer independently matched the PNG hashes and checked the labels, instance rows, ports, live Slang status and About version against the displayed windows. [README](../../README.md) · [Session excerpts](workbench-session.log)

## Reproduction

1. Use the pinned Qt image and a read-only mount of the source snapshot at `/vedit-build`. Mount `tests/fixtures/signal_trace` at `/signal_trace`, a writable isolated profile at `/capture/profile`, and the Noto CJK font directory at `/usr/local/share/fonts/capture-noto`. Set `"ui.language" = "zh_CN"` in the profile's `settings.toml`.
2. Start a private display with `Xvfb :99 -screen 0 1440x900x24 -dpi 96 -nolisten tcp`. Set `DISPLAY=:99`, `QT_QPA_PLATFORM=xcb`, `QT_OPENGL=software`, `LIBGL_ALWAYS_SOFTWARE=1`, `LANG=C.UTF-8` and `VEDIT_NO_ENV_AUTOCAPTURE=1`. Use the private profile as `HOME` and a private `XDG_RUNTIME_DIR` with mode 0700.
3. Resolve Slang CLI and server from `/vedit-build/build/slang/out`. For this bare build, set `VEDIT_VHDL_LS`, `VEDIT_GHDL` and `VEDIT_VSG` to the staged VHDL payload tools. The capture used `vhdl_ls 0.88.0`, `GHDL 6.0.0` and `VSG 3.36.0`. VSG ran through a local launcher calling its installed entry point with the payload's CPython. Run `vedit-app --version`, then `vedit-app --state-dir /capture/profile --no-session-restore /signal_trace /signal_trace/top.sv`.
4. Resize the VEdit client window to 1440 × 900. Import `/signal_trace/sources.f` from the Project panel and wait for the RTL catalog and live diagnostics. Close the unused Project LINT dock, widen the left dock enough to show five tabs, and widen and resize the right docks enough to show the expanded `top` instance rows and all three ports. Open `leaf.sv` as a second tab, switch back to `top.sv`, and zoom in twice. Move the pointer away from the panels. The second capture session restored the same imported filelist from its isolated project profile.
5. Capture client pixels with `XGetImage` and encode the RGB output to PNG. The capture session used XTEST for the actual pointer and keyboard input. Open **帮助 → 关于 VEdit**, capture that dialog and hash both PNGs with `sha256sum`. Timing and diagnostic timestamps in the workbench can vary.
