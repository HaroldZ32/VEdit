# Signal trace elaboration deadline

Baseline revision `2fc6ed64f8b994bc7190b3c0e19180e1417f5689` matches the published `dev` branch. The regression uses the existing signal trace fixture and the pinned Slang 12.1.0 compiler, with a real 31-second delay before the compiler runs. It exercises saved and legacy trace jobs through the C ABI. The fast control runs an explicit short budget on both entry points and releases a running default saved trace.

Cargo and rustc both reported version 1.99.0 via the installed `stable` toolchain. The separate `1.99.0` rustup entry lacks Cargo. The run used a writable Cargo cache and target directory under the checkout. `VEDIT_SLANG` pointed at the parent checkout's existing `build/slang/out/slang` artifact, SHA-256 `63cb60a05f6ca57f648b8e2ef6de61ee0a3132c1c9d481f831dba52388832252`.

| Check | Command | Observation |
|---|---|---|
| Before the fix | `cargo +stable test --locked -p vd-ffi --test trace_saved trace_deadline::default_traces_can_finish_after_thirty_seconds -- --ignored --exact --nocapture` | Saved trace failed with `slang timed out at 30 seconds (30000 ms)` after 30.003 seconds. [Log](before.log) |
| Fixed trace | `cargo +stable test --locked -p vd-ffi --test trace_saved -- --include-ignored --nocapture` | All six tests passed. The saved and legacy paths returned driver `top.u0.q` after 31.022 and 31.020 seconds. Each reported the explicit 150 ms timeout. Releasing the running saved trace reaped its compiler in 1 ms and left no saved index. [Log](trace-saved.log) |
| Hierarchy and catalog | `cargo +stable test --locked -p vd-deeplint --test hierarchy --test catalog` | 17 hierarchy tests and 48 catalog tests passed. Three pre-existing catalog scale cases were ignored. [Log](hierarchy-catalog.log) |
| Batch and single-file lint, fast trace | `cargo +stable test --locked -p vd-deeplint --test fake_binary --test engine_batch -p vd-ffi --test qt_abi_guard --test trace_saved -- --skip default_traces_can_finish_after_thirty_seconds` | 13 batch lint, 15 single-file lint and 5 trace tests passed. The pre-existing batch flood case was ignored. [Log](ffi-lint-controls.log) |
| Rust lint and format | `cargo +stable clippy --locked -p vd-deeplint -p vd-ffi --all-targets -- -D warnings` and `cargo +stable fmt --all -- --check` | Both exited zero. [Clippy log](clippy.log) |
| Qt header guard | `cargo +stable test --locked -p vd-ffi --test qt_abi_guard -- --nocapture` | The guard explicitly skipped compilation because host Qt6 development files were unavailable. The runtime checks above exercised the trace C ABI from Rust. [Log](qt-abi.log) |
