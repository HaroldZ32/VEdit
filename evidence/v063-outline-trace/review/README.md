# Independent VEdit 0.6.3 verification

The baseline is the published Linux x86_64 AppImage. Its SHA256 matched the release manifest (`cde1eabd15e5afe7c023fa201b378a121a1427d2fd09f3a6e0c4207e68c1e2d3`). The extracted package reported VEdit 0.6.3, Slang 12.1.0+0, and slang-server 0.3.1+2ad996f-vedit.9ca1b597c400. The candidate is the rebuilt Qt binary from `73bbf62ed69dc48ba69739c215f8d11dcfa9dff4`, launched inside a local AppDir with the released libraries, plugins, and HDL tools. [Published release](https://github.com/HaroldZ32/VEdit/releases/tag/v0.6.3)

| Scenario | Runtime evidence |
|---|---|
| Import a two-file manifest with an unrelated 270-character module name | The release suppressed the active source’s genuine unknown-module error and displayed “The Slang project library could not be prepared.” The candidate shows the missing-module diagnostic and the automated test also finds the symbols. [Before](baseline-outline-imported.png) · [After](final-outline.png) |
| Open the legal 270-character module in a project with no usable aliases | The candidate reports the incomplete library and still shows the source diagnostic. The Qt test reads the full status text from the Outline panel. [Native capture](final-outline-all-long.png) |
| Import 1,173 files and run Trace Driver on `first` in `top.sv` | The candidate opened `leaf.sv`, the final filelist entry, and highlighted `q` at 1:57. [Native capture](final-large-trace.png) |
| Exercise the default advisory with real Slang | The release’s source tag emits `limit 1000` at 1,173. The candidate compiles and finds the last module, driver, and load at 1,173, 10,000 and 10,001. Only 10,001 emits the new `limit 10000` advisory. [Observed checks](checks.log) |
| Reopen a legacy saved trace graph whose file advisory hid its instance advisory | The saved-trace ABI test checks ordinary cache reuse, the neutral legacy notice, explicit refresh for instance-count recovery, and subsequent reuse. [Observed checks](checks.log) |

The GUI cases used real X11 input events in isolated Xvfb sessions with Qt `xcb`. The names visible in the captures belong to test fixtures.

## Build and test commands

The scoped Qt run used the cached `vedit-qt6-build:ubuntu-normal-t2-final` container (Qt 6.10.2, KF6 6.24.0, GCC 15.2, tree-sitter 0.25.9). Its source mount was `/vedit-build`. It used the worktree’s generated ABI header and a fresh Rust archive built with Rust 1.99.0 and locked dependencies. Debug symbols were omitted to fit available disk space.

```sh
RUSTUP_TOOLCHAIN=stable cargo build --locked --offline --release -p vd-ffi --jobs 6
cmake -S . -B target/qt6-v063-verify -G Ninja \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  '-DCMAKE_CXX_FLAGS_RELWITHDEBINFO=-O2 -g0 -DNDEBUG' \
  '-DCMAKE_C_FLAGS_RELWITHDEBINFO=-O2 -g0 -DNDEBUG' \
  -DVEDIT_USE_HOST_DEPS=OFF \
  -DVEDIT_RUST_FFI_LIB=/vedit-ffi/libvd_ffi.a \
  -DVEDIT_RUST_FFI_INCLUDE=/vedit-build/crates/vd-ffi/include
cmake --build target/qt6-v063-verify --parallel 4 --target \
  vedit-app vedit-signal-trace-selftest vedit-realtime-context-e2e \
  vedit-slang-build-context-e2e vedit-realtime-depth-switch-e2e \
  vedit-diagnostics-product-seam vedit-workspace-search-selftest
ctest --test-dir target/qt6-v063-verify --parallel 1 --no-tests=error -V \
  -R '^vedit-(realtime-(context|hierarchy|depth-switch)-e2e|slang-build-context-e2e|diagnostics-product-seam|signal-trace.*|workspace-search-selftest|app-ffi-abi-selftest)$'
RUSTUP_TOOLCHAIN=stable cargo test --locked --offline --release -p vd-deeplint --test catalog \
  default_file_advisory_allows_large_catalog_and_trace_inputs -- --exact --nocapture
RUSTUP_TOOLCHAIN=stable cargo test --locked --offline --release -p vd-ffi --test trace_saved -- --nocapture
```

The host entry `bash scripts/build-qt.sh --host --no-test` stopped because Ninja was missing. The scoped container build and checks used the release’s Slang, slang-server, and Verible. CTest ran serially after two expensive trace cases exceeded their preparation deadline in a parallel run. The final serial suite passed 12 of 13 tests on its first run. The ordinary trace test missed its shortcut-rebind and chooser-dismissal assertions, then passed on an isolated rerun of the same binary with `ctest --test-dir target/qt6-v063-verify --parallel 1 --no-tests=error -V -R '^vedit-signal-trace-selftest$'`. The route-level and Rust ABI results are in [checks.log](checks.log).
