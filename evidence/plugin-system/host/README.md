# VEdit plugin host checks

The Qt Release build used `vedit-review-native:pr52` with Qt 6.10.2 and KF6 6.24.0. The Rust static library was rebuilt from the same worktree with `cargo build --offline --locked -p vd-ffi --release`. Both `vedit-app` and `vedit_scala` compiled. The worktree used `151d0af` as the base with the plugin changes applied.

`ctest --test-dir /out/gui/qt -R '^(vedit-plugin-host-tests|vedit-app-shell-selftest|vedit-app-ffi-abi-selftest)$' -V` passed all three checks. The host fixture exercises failed starts, incompatible ABI, a symlink escape, deterministic duplicate handling, two independent providers, Project commands, View toggles, pane controls, UTF-8 input, project and KTextEditor saves, process streaming and cancellation, and action/widget removal at shutdown. [CTest log](ctest.log)

An xcb run via `xvfb-run -a ./vedit-plugin-host-tests …` exercised the real widgets through Qt mouse and key events and captured the two docks with a SystemVerilog document open. The image uses an ASCII note because the test image has no CJK fonts. The fixture separately asserts the exact UTF-8 input after submission. [xcb log](xcb.log) · [Workbench capture](workbench.png)

Two ordinary `vedit-app --hold 300 --no-session-restore` launches used fresh state directories under Xvfb. Startup with empty install roots succeeded. Startup with an explicit root logged successful loading of both `rust-panel` and `scala`. [Empty installation](startup-empty.log) · [External providers](startup-plugins.log)
