# Native Qt plugin panel verification

The shared Qt 6.10.2 and KF6 6.24.0 Release build produced `vedit-app` with SHA-256 `33a7677f23b3869316f73a60dd714d71eefb1c87fd25f6711af652c122c1686e`. The worktree used `151d0af` as its base. [Build log](build.log)

`ctest --test-dir /out/gui/qt -R '^(vedit-plugin-native-panel-tests|vedit-plugin-host-tests|vedit-app-shell-selftest|vedit-app-ffi-abi-selftest)$' -V` passed all four tests. The native fixture opened a plugin-owned `QTreeWidget` from the live View menu, collapsed and expanded the tree with the keyboard, selected `u_uart` with a mouse event, and reopened the same widget via the plugin command. The xcb run repeated those checks via Xvfb and captured the resulting dock next to KTextEditor. [CTest log](ctest.log) · [xcb log](xcb.log) · [Workbench capture](workbench.png)

The fixture observed `widget-destroy`, `stop`, `unload` in that order for a visible dock, a dock left pending in staging, a failed `start`, and a factory that created a widget and returned null. Failure cases left no panel or commands in the shell. A separate ordinary product startup with the final binary exercised success and both rejection paths, again checking that same ordering. [Product startup log](startup.log)
