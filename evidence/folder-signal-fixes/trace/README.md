# Large-project signal trace

Baseline `ed048edb13a53cae37a9a5a2f54287bffb5ab824` is VEdit 0.6.0. The native selftest opens the real KTextEditor view, imports the fixture's filelist and exercises the registered `signal.trace.driver` and `signal.trace.load` actions. Both start from `first` in `top.sv`. It requires the resulting document and cursor to be `leaf.sv:1:57` and `top.sv:6:19` respectively, using one-based editor coordinates. Fixtures use synthetic SystemVerilog in disposable Qt directories and the pinned slang `12.1.0+0` binary with SHA-256 `63cb60a05f6ca57f648b8e2ef6de61ee0a3132c1c9d481f831dba52388832252`.

## Baseline reproduction

| Native test | Fixture | Observed result |
| --- | --- | --- |
| `vedit-signal-trace-oversize-selftest` | Four sources, 1,000 generated noise modules and the signal fixture, 138,188,283-byte AST | Both directions jumped to the expected locations. |
| `vedit-signal-trace-deep-selftest` | Same four sources with an additional chain of 64 instantiated modules, 138,498,951-byte AST | Both directions launched slang and displayed `Signal tracing failed.` with a misleading catalog limit. |
| `vedit-signal-trace-many-files-selftest` | Same signal fixture and oversize noise plus 2,100 comment-only `.sv` files | The editor expanded all 2,104 sources. F7 and F9 had no effect. Both actions reported a 2,000-file limit in their tooltips. The wrapper recorded zero trace compiler runs. |

The first case distinguishes raw AST size from nesting. The real slang depth test also failed through Rust with `AstJsonNestedTooDeep { measured: None }`. With the editor gate removed, the same imported 2,104-file project reached a second gate in the C ABI. Both directions reported `Could not start signal tracing. signal tracing supports up to 2000 source files` and the compiler wrapper produced no AST. [Native baseline](qt-red.log) · [Rust baseline](rust-red.log) · [C ABI limit](qt-ffi-limit.log)

## Fix

The trace projection keeps the existing streaming fast path. If the default JSON recursion guard trips, the trace worker measures the compiler output's nesting with the catalog's iterative scan and retries on a bounded larger stack. Projection, graph construction and recursive disposal stay on that stack. A Rust regression accepts 1,024 container levels and refuses 1,025 before recursive parsing. The projection and graph retention budgets, cancellation checks, and compiler timeout still apply. The separate 64-instance Rust fixture queries a signal at the deepest level and checks both endpoint positions.

Both the editor and the C ABI accept expanded SystemVerilog filelists beyond 2,000 entries. A trace may reuse its index when the file system can watch the complete set of sources and dependencies within 4,000 paths. Otherwise each invocation elaborates afresh. The current source is still watched for the cold request if the project exceeds the watch budget. The running and terminal failure messages have no six-second expiry. A subsequent shell message may replace them.

## Commands and coverage

The Qt probes run inside `vedit-qt6-build:ci-ubuntu-mirror-t25-8e1d491d` (image SHA-256 `21b17947963ee00e16e71fcdd20b4bbb051ab9ad28b988035b12262d8263790b`), with the worktree mounted at `/vedit-build`. Baseline runs bind-mounted the baseline Rust archive at `/tmp/libvd_ffi.a` (SHA-256 `31b2f378252023413c275aa1cbaf82238470cf5283d60404e8b8c4458a609544`). The fixed run rebuilt `vd-ffi` with `cargo build --locked --offline -p vd-ffi --release` in `vedit-build:local` and bind-mounted the resulting archive at the same path (SHA-256 `f22f8cf62c6a68d8b731b6b452d9224a3be9d670c74f29fd017216fbcbbc598d`). The relinked Qt selftest's SHA-256 was `5adcb5b73583d25327d6caa3bd282e44b6e4b1bab60dff5f1baa90ec665326fc`.

```sh
cmake --build target/qt6-trace-window --target vedit-signal-trace-selftest -j 4
ctest --test-dir target/qt6-trace-window -V -R '^vedit-signal-trace(-oversize|-deep|-many-files)?-selftest$'
for scenario in --deep --many-files; do
  xvfb-run -a -s '-screen 0 1280x900x24' env QT_QPA_PLATFORM=xcb VEDIT_NO_ENV_AUTOCAPTURE=1 \
    target/qt6-trace-window/src/app/vedit-signal-trace-selftest \
    tests/fixtures/signal_trace build/slang/out/slang "$scenario"
done
```

CTest passed all four editor tests in 17.59 seconds. Both formerly failing projects jumped to the exact coordinates in both directions and reused one elaboration for the two requests. The many-file AST was 138,402,483 bytes. Both cases also passed on Xvfb with Qt's xcb platform. Cold driver action times there were 2,061 ms for the deep fixture and 1,979 ms for the 2,104-file fixture. The warm load completed within the millisecond timer's precision in both. Both cases also verified source-edit invalidation and retirement of a pending compiler before a replacement starts. [Qt CTest](qt-green.log) · [Qt xcb](qt-xcb.log)

Rust checks used the installed 1.99.0 `stable` toolchain and prepopulated Cargo registry inside the worktree. The locally named `1.99.0` toolchain lacked the Cargo component.

```sh
export VEDIT_SLANG="$PWD/build/slang/out/slang"
export CARGO_HOME="$PWD/target/cargo-home"
export CARGO_TARGET_DIR="$PWD/target/trace-cargo"
cargo +stable test --locked --offline -p vd-deeplint --test hierarchy navigation_finds_both_directions_in_a_deep_elaborated_design -- --exact
cargo +stable test --locked --offline -p vd-deeplint --lib --test hierarchy --test catalog --test real_slang
cargo +stable clippy --locked --offline -p vd-deeplint --all-targets -- -D warnings
cargo +stable test --locked --offline -p vd-ffi --lib deeplint::
cargo +stable clippy --locked --offline -p vd-ffi --lib -- -D warnings
```

Rust finished with 192 deep-lint tests and 10 FFI tests passed. Three existing opt-in catalog tests were ignored. Both Clippy checks and the scoped `rustfmt +stable --check` passed. [Rust checks](rust-green.log) · [FFI checks](ffi-green.log) · [Deep-lint Clippy](clippy.log) · [FFI Clippy](ffi-clippy.log)

## Cold requests above the watch budget

A 4,104-file xcb probe held the shell wrapper after slang wrote its AST. Editing the unwatched `leaf.sv` during the hold then releasing it reproduced a jump to the old line 2. A fourth request performed a new elaboration and reached the updated `leaf.sv:3:57`. The compiler recorded four invocations for four requests. [Cold baseline](qt-uncached.log)

The trace worker now compares explicit compiler input metadata before elaboration and after index construction. It also checks timestamps of dependencies reported by slang before handing off the report. A missing, incomplete or over-budget manifest prevents warm caching. Dependency scanning checks up to 4 MiB of the manifest and retains at most 4,000 paths for cache admission. The focused native test holds a third real elaboration after AST output, edits a non-origin file and requires the editor to stay on the origin with the retry message. The fourth request must jump to the updated line, and all four requests must run slang. [Manifest regression](rust-snapshot.log)

All five editor trace tests passed on the integrated archive in 25.20 seconds. The cold scenario also passed on xcb/Xvfb with `--uncached`. The integrated archive SHA-256 was `e5195827208a181d72d247dd6a8f1c55934e8671cacf29793760b7674b65f9b9` and the Qt selftest SHA-256 was `2d9c59bf18f0a73b2e72167fa6ea5d51b6a3e61b0ad0767a5d166325e78d1612`. [Final CTest](qt-snapshot-final.log) · [Cold xcb](qt-uncached-xcb.log) · [Final FFI and Clippy checks](ffi-snapshot.log)

```sh
ctest --test-dir target/qt6-trace-window -V -R '^vedit-signal-trace(-oversize|-deep|-many-files|-uncached)?-selftest$'
xvfb-run -a -s '-screen 0 1280x900x24' env QT_QPA_PLATFORM=xcb VEDIT_NO_ENV_AUTOCAPTURE=1 \
  target/qt6-trace-window/src/app/vedit-signal-trace-selftest \
  tests/fixtures/signal_trace build/slang/out/slang --uncached
```

## Limits

The customer design was unavailable. The largest measured native file set was 4,104 sources. Explicit input checks compare file metadata. Manifest-listed implicit dependencies are checked within the bounded scan using their modification timestamps. These checks detect ordinary edits during compilation and index construction within their respective observation windows. Existing slang elaboration depth and execution limits apply.
