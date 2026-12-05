# Plugin SDK v1 evidence

The SDK, examples and author contract are in the shared `feat/plugin-system` checkout. The source under test is the T2 change based on `origin/dev` `151d0af`. See the [v1 author guide](../../../docs/PLUGIN_API.md) for the install and build commands.

| Check | Observed result | Log |
| --- | --- | --- |
| Cargo formatting, offline build and Clippy with warnings denied | All exited zero using stable Rust 1.99.0. | [Rust](rust.log) |
| Rust ABI start, event and stop bridge | 2 passed. The tests checked rejection of a short host prefix and round-tripped a command and async-process arguments through ABI callbacks. | [Rust](rust.log) |
| C11 and C++17 compatibility | The C11 header syntax check passed. The C++17 host and C++ sample compiled with warnings denied and address and undefined-behavior sanitizers. The loader printed `cpp-panel PASS` and `rust-panel PASS`. | [Native ABI](native-abi.log) |
| Rust ABI pointer and state handling under Miri | 2 passed in each of four runs on nightly 1.102.0, including strict provenance and symbolic alignment under both Stacked Borrows and Tree Borrows. | [Miri](miri.log) |

The native smoke test uses `dlopen` and the public C header to load both real shared libraries. It registers both commands and docks, activates each command, drives the Rust input control and editor events, checks the panel and output strings, and calls stop before unloading. The native sanitizer run instruments the C++ code. Miri exercises the Rust callback bridge with a Rust test host. Qt editor, process execution, packaging and Scala checks belong to their respective integration lanes.

The independent GUI verifier can install the shared Rust artifact from `target/plugin-sdk-t2/debug/libvedit_rust_panel.so` with `plugins/examples/rust-panel/plugin.json`.

## Optional Qt6 native dock extension

| Check | Observed result | Log |
| --- | --- | --- |
| Extended Rust ABI and portable plug-ins | Three Rust tests passed. The extension test accepted the full table and rejected both a partial tail and a null callback. Both portable shared libraries passed under a host advertising the original core size. | [Compatibility](qt-extension-rust.log) |
| Extended Rust ABI under Miri | Three tests passed in all four configurations with both borrow models represented. | [Miri](qt-extension-miri.log) |
| Qt6 widget lifecycle | Five address and undefined-behavior sanitizer checks passed with Qt 6.10.2. The mock host showed the tree, selected `u_uart`, tested both rollback paths, and rejected legacy and null feature slots. Normal shutdown and both rollback paths recorded `widget-destroy`, `stop`, and `unload` in order. | [Native Qt test](qt-panel.log) |
| Uninstrumented shared library | The verifier can install `plugins/examples/qt-tree/plugin.json` and `/out/sdk-qt/libvedit_qt_tree.so` from the shared build container. | [Artifact](qt-build.log) |

The lifecycle test loads the actual C++ plugin shared library and uses Qt6's real `QDockWidget`. The 640 × 320 PNG was captured by the same sanitizer run. The Vision Analyst and Architect both passed the single fixture view. They reported legible `Instance` and `Module` headers, two indented children, and an uninterrupted selection highlight on `u_uart`. The Architect also checked the ordered shutdown and rollback markers. Integration into the VEdit editor host is verified separately. [Rendered Qt tree](qt-tree.png)
