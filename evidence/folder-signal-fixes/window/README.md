# Qt signal trace result lifetime

Baseline is `ed048ed` from `origin/dev`. The regression extends `vedit-signal-trace-selftest` and uses the existing `tests/fixtures/signal_trace` SystemVerilog project.

## Reproduction hypotheses

- Direct result activation explicitly dismisses the dialog. The first mouse double-click should deliver a navigation, and the original dialog should still be visible when it returns.
- Qt focus transfer or a same-project editor change dismisses the dialog independently. A jump and an explicit editor tab change should leave the same result tree available.
- A trace completion outlives a replacement command or project switch. The old dialog should disappear as the next trace starts, and an in-flight result must stay absent after the root changes.

## Result

The baseline double-click delivered the correct cross-file jump, then hid the chooser. With the change, the same chooser stayed visible and a second double-click navigated to the next result. The source positions were `top.sv:7:17` and `top.sv:8:17`.

The offscreen and XCB runs also verified that the result survives an editor file and focus change and a same-project model refresh. Starting the next trace dismissed the old result before the replacement arrived. The Close button destroyed the replacement, a project switch dismissed a displayed result, and a pending trace from the old project did not reopen it.

- Baseline CTest exited 8 with one lifecycle failure. It delivered the first double-click and failed `first jump keeps the original chooser visible`. See [red-offscreen.log](red-offscreen.log).
- Updated CTest passed both the regular and oversized trace cases. The regular case reported `failures=0`. See [green-offscreen.log](green-offscreen.log).
- XCB under Xvfb delivered the same mouse and keyboard interactions. The regular case exited 0 and captured five PNGs. See [green-xcb.log](green-xcb.log) and [the chooser after the first jump](after-jump.png).
- The native window capture also covered [the direct chooser](direct.png), [the driver chain](driver-chain.png), [the load chain](load-chain.png), and [the depth-capped chain](capped-chain.png).

## Commands and limits

These commands ran in `vedit-qt6-build:ci-ubuntu-mirror-t25-8e1d491d` with the worktree mounted at `/vedit-build`. The image ID starts with `21b17947963e`. The worktree Rust baseline archive SHA-256 was `31b2f378252023413c275aa1cbaf82238470cf5283d60404e8b8c4458a609544`. The real slang CLI SHA-256 was `63cb60a05f6ca57f648b8e2ef6de61ee0a3132c1c9d481f831dba52388832252`.

```sh
cmake -S . -B target/qt6-trace-window -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS_RELEASE='-O0 -DNDEBUG' \
  -DVEDIT_RUST_FFI_LIB=/tmp/libvd_ffi.a \
  -DVEDIT_RUST_FFI_INCLUDE=/vedit-build/crates/vd-ffi/include
cmake --build target/qt6-trace-window --target vedit-signal-trace-selftest --parallel 4
ctest --test-dir target/qt6-trace-window -V -R '^vedit-signal-trace-(oversize-)?selftest$'
evidence=/vedit-build/evidence/folder-signal-fixes/window
VEDIT_NO_ENV_AUTOCAPTURE=1 QT_QPA_PLATFORM=xcb xvfb-run -a \
  target/qt6-trace-window/src/app/vedit-signal-trace-selftest \
  /vedit-build/tests/fixtures/signal_trace /vedit-build/build/slang/out/slang \
  "$evidence/direct.png" "$evidence/driver-chain.png" "$evidence/load-chain.png" \
  "$evidence/capped-chain.png" "$evidence/after-jump.png"
```

The tests drive the native Qt window and the real trace compiler through the application's registered actions. The mouse and keyboard input is synthesized by Qt Test. The initial tests used the baseline Rust archive. The combined product build and independent acceptance belong to the shared verification task.

## Follow-up on cache invalidation

The follow-up regression first reproduced dismissal during a save in the editor, an external source edit, and a slang tool change. After the fix, the same visible chooser retained its frame geometry through buffer edits, save, external edit, filelist removal and reimport, and clearing and restoring the slang path. See [follow-up red](followup-red.log) and [follow-up XCB](followup-xcb.log).

The oversized cases confirmed cache behavior separately. An external edit kept the shown chooser in place but forced fresh elaboration on the next request. A second edit canceled that pending request. The real held compiler exited without reopening the prior chooser, and a replacement trace returned the expected driver. See [follow-up CTest](followup-green.log).

The follow-up used the same Qt image and commands above. The Rust archive mounted at `/tmp/libvd_ffi.a` was `target/trace-final-rust/release/libvd_ffi.a`, SHA-256 `f22f8cf62c6a68d8b731b6b452d9224a3be9d670c74f29fd017216fbcbbc598d`. The CTest selector was `^vedit-signal-trace(-oversize|-deep|-many-files)?-selftest$`. All four passed, and the XCB run exited 0 with `failures=0`. The PNGs above were refreshed from this run. See [build output](followup-build.log).
