# VEdit 0.5.1 README workbench image

Captured on 2026-11-30 from the root checkout on `release/0.5.1` at `f8978c0b300cdd2083a9c37f6351341d6903e007`. The tracked build inputs and public fixture matched that commit. The [README image](../../docs/images/vedit-workbench.png) is the client area of the running Qt6 product window on a private Xvfb display.

| Item | Observed result |
| --- | --- |
| Product binary | `target/qt6-build/src/app/vedit-app`, mounted at `/vedit-build/target/qt6-build/src/app/vedit-app` |
| Product SHA-256 | `f3d364cf583bee60ae18c176dce6960d70363d11beb1dc2e686a5a210fc25046` |
| Product `--version` on xcb | `vedit-app 0.5.1`, exit 0 |
| Simplified Chinese catalogue | `target/qt6-build/src/app/translations/vedit_zh_CN.qm`, SHA-256 `ad00c4ef851f71e6670bd99db0a541144ec4734f44d4a45af69a788309aec20e`, 1,900 finished translations |
| X11 product window | `VEdit — top.sv`, XID `0x200007`, 1440 × 900 at `+0+0` |
| PNG | 1440 × 900, RGB, 208,080 bytes. Pillow decoded and verified the PNG successfully. |
| PNG SHA-256 | `dc8f44d42769df2e720ee293f046b441817a48a48a0ec2561a300424abcb3f4a` |
| Previous PNG SHA-256 at the candidate commit | `558a82908320103ac7564c56ca1562eec07c875d6ad60bad143c5ad33a83c0cc` |
| Documentation gate | `bash build/gates/docs.sh` confirmed that current release references match `0.5.1`, exit 0 |

The [README alt text](../../README.md) identifies VEdit 0.5.1 in Simplified Chinese, `top.sv`, the imported `sources.f`, the expanded module tree and the three `top` ports.

The image shows the actual [signal_trace fixture](../../tests/fixtures/signal_trace/sources.f). The project dock lists one filelist and three SystemVerilog files. The editor has `top.sv` and `leaf.sv` tabs, with syntax-highlighted `top.sv` active. Slang populated a four-module catalog with two roots. The expanded `top` row shows two instances of `leaf` and one of `io`. The interface lists `clk`, `a`, and `b`. The outline shows zero errors and two unused-net warnings for the active file.

## Reproduction

Run from the root checkout with the pinned images and the usual local Slang inputs available. The Rust release archive was rebuilt with `scripts/build-qt.sh --no-test`, using `VEDIT_SKIP_IMAGE_BUILD=1` and an ignored `VEDIT_CI_LOG_DIR`. The Rust image was `vedit-build:local` (`sha256:0798e93a6d3026424dfcda486014462298474a3e773e448e31856028f921a0e0`), with Rust 1.99.0. After the archive build, the wrapper returned exit 101 on `product_lsp_session_start_injects_the_imported_selection`. The pinned rerun of `cargo test --locked -p vd-ffi --test env_effective` returned exit 0 with 3 passed and 0 failed. The full wrapper and Qt CTest suite were outside the completed checks.

Configure and build the native product target with the generated Rust archive and header. The build completed all 209 Ninja steps and returned exit 0.

```sh
docker run --rm --network none -v "$PWD:/vedit-build" -w /vedit-build \
  -e HOME=/tmp -e LANG=C.UTF-8 vedit-qt6-build:local bash -ec '
  cmake -S . -B target/qt6-build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_CXX_FLAGS="-Wall -Wextra" \
    -DVEDIT_RUST_FFI_LIB=/vedit-build/target/release/libvd_ffi.a \
    -DVEDIT_RUST_FFI_INCLUDE=/vedit-build/crates/vd-ffi/include
  cmake --build target/qt6-build --parallel 4 --target vedit-app
'
```

The build and capture used `vedit-qt6-build:local` (`sha256:809c8072ac65be85a15bfc010400f1a0b2cffa10966cfebd4e7dcd0b418360c1`). Its versions were Qt 6.10.2, KF6 and KTextEditor 6.24.0, tree-sitter 0.25.9, CMake 4.2.3, Ninja 1.13.2, and Xvfb `2:21.1.22-1ubuntu1.3`. Capture tools were Docker 29.10.1, Xlib `XGetImage`, XTEST `libXtst` 1.2.5, Python 3.14.4 and Pillow 12.1.1.

1. Run the pinned Qt image with networking disabled. Mount the root checkout read-only at `/vedit-build`, `tests/fixtures/signal_trace` read-only at `/signal_trace`, and an isolated writable profile at `/capture/profile`. Bind the host Noto CJK font directory into `/usr/local/share/fonts/capture-noto` read-only. The font package was `fonts-noto-cjk` `1:20240730+repack1-1build1`. `fc-match` resolved Noto Sans CJK SC and Noto Sans Mono CJK SC from `NotoSansCJK-Regular.ttc`.
2. Write `"ui.language" = "zh_CN"` to `/capture/profile/settings.toml`. Use that profile as `HOME` and `XDG_RUNTIME_DIR` with mode 0700. Set `LANG=C.UTF-8` and `VEDIT_NO_ENV_AUTOCAPTURE=1`. Set `VEDIT_SLANG` to the repository-built Slang 12.1.0 at `/vedit-build/build/slang/out/slang`. Set `VEDIT_SLANG_SERVER` to the extracted pinned slang-server 0.3.1+ executable. Set `VEDIT_VHDL_LS`, `VEDIT_GHDL`, and `VEDIT_VSG` to the existing AppDir wrappers in `/vedit-build/packaging/runtime/out/AppDir/bin` so the workbench can discover those installed tools. The wrappers reported vhdl_ls 0.88.0, GHDL 6.0.0 and VSG 3.36.0.
3. Start `Xvfb :99 -screen 0 1440x900x24 -dpi 96 -nolisten tcp`. Export `DISPLAY=:99`, `QT_QPA_PLATFORM=xcb`, `QT_OPENGL=software` and `LIBGL_ALWAYS_SOFTWARE=1`. From `/signal_trace`, run `/vedit-build/target/qt6-build/src/app/vedit-app --version`, then run the same binary with `--state-dir /capture/profile /signal_trace /signal_trace/top.sv` to open the normal workbench.
4. Size the X11 client window to 1440 × 900. Close the unused Project LINT dock using its close button. In the Project dock select **导入 filelist…** and open `sources.f`. Wait for the Slang catalog and realtime diagnostics. Double-click `leaf.sv` in the Files dock, then select the `top.sv` tab and the `top` row in the module tree. Widen the right dock group and adjust its splitters until the three Interface port rows fit. Zoom the active editor twice with Ctrl+Plus and move the pointer away from the content.
5. Read the product XID with an X11 window utility, then capture its client pixels. The recorded PNG was made by passing `XGetImage` RGB pixels to Pillow as PPM and encoding them directly to PNG. A standard X11 equivalent is `import -window "$window_id" workbench.png` on the same display. Neither path needs an application capture flag. Hash the binary and PNG with `sha256sum`. Catalog timings and the clock in the outline can vary between sessions.

Local build and session transcripts are under ignored `target/readme-native-051/` as `build.log`, `qt-product-build.log`, `rust-env-recheck.log`, and `final-session.log`.
