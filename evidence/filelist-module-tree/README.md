# Module coverage after filelist import

The two-file [fixture](fixture/sources.f) imports successfully into both VEdit builds. With separate compilation units, each file has its own macro scope and `top` instantiates `child`. The catalog’s switch to Slang’s `--single-unit` in `669be73cd0e33e7465643d7ff3ddc0e4e3ccc3d1` lets the macro in `top.sv` suppress the guarded declaration in `child.sv`. Slang then reports `unknown module 'child'` and emits a partial AST containing `top` alone. The compiler trace lists both source files in every run. [Compiler toggle](slang-mode-toggle.log)

## Tested versions

| Source | Observation on the same fixture |
| --- | --- |
| `v0.6.1` at `b51ed893be10a5192402159cc3aa5f483e41003d` | The catalog returned `child` and `top`. The tagged Rust probe exited 0. [Log](v0.6.1.log) |
| `v0.6.2` at `53e03bf4a3fb666e8846801823e679e7c27bd698` | The catalog returned only `top`. The tagged Rust probe failed on the missing `child`. [Log](v0.6.2.log) |
| `origin/dev` at `0b772bad430ee3fdcee1393fc6c9d596c713c9f3` | The Rust regression failed the same way. The Qt test imported three sources and catalogued two modules, losing the generated `leaf` instances and the `mid.sv` → `leaf.sv` dependency. [Rust](rust-red.log) · [Qt xcb](qt-red.log) |
| Patched `origin/dev` | The Rust regression passes for Auto and explicit top. The same Qt test gets all three modules, all four specialized `leaf` sites and the `mid.sv` → `leaf.sv` dependency. It reports 87 checks, zero failures and one skip for generated build-file contents. [Rust](rust-green.log) · [Qt xcb](qt-green.log) |

The fix retries the same project inputs as independent units when the ordered invocation reports a compiler error. The retry uses the time remaining in the catalog’s budget. A successful ordered run takes precedence. The retry must exit successfully and pass the catalog parser before it can replace the ordered result. The Rust catalog suite also passes its existing ordered macro, explicit top, include ownership, library scope and duplicate resolution checks. [Catalog tests](retry-green.log)

## Full application on Xvfb

Both builds accepted the `.f` through the visible **Import** button and reported two listed sources. The baseline showed only `top`. The fixed module tree showed `child`, instance `u_child`, at `top.sv:1:19`. Clicking **Go to Definition** opened `child.sv` at 2:8. Clicking **Go to Instantiation** opened `top.sv` at 1:19. Both applications exited 0 through **File → Quit**. [Baseline tree](red-tree.png) · [Definition](green-definition.png) · [Instantiation](green-instantiation.png) · [Baseline application log](product-red.log) · [Fixed application log](product-green.log)

The test lane built VEdit with Rust 1.99.0 and Qt 6.10.2 / KF6 6.24.0 in `vedit-qt6-build:vepk-candidate-20261205` (`sha256:eef5d09cf639998ef7d3834fc8f9d41e71f1f947be1afa2f673e14b07fca1050`). Slang 12.1.0+0 had SHA-256 `63cb60a05f6ca57f648b8e2ef6de61ee0a3132c1c9d481f831dba52388832252`. The baseline app had SHA-256 `5b1152cbe12e92a815d99ecb04dcfb6faa6e9b19714d0d7c661ba02a82845cb7`. The fixed app had SHA-256 `290a9671f56b78257ec7cae126f36a9d581e00a0737948113586df261c1c06e1`. [Baseline build](qt-baseline-build.log) · [Fixed build](qt-fixed-build.log)

All four selected CTests passed after configuring the test to find the real Slang executable. The first CTest run had an empty Slang path in the catalog test’s generated registration. The xcb module-closure run itself passed on that attempt. [Passing CTests](qt-ctest.log)

`cargo +stable test --offline --locked -p vd-deeplint -p vd-config -p vd-ffi --no-fail-fast` passed 545 tests with five explicitly ignored after the retry validation correction. The run used the pinned Slang CLI and Verible lint. `cargo +stable fmt --all -- --check` and `git diff --check` passed. [Final Rust crate suites](retry-full-rust.log)

## Retry output validation

A simulated Slang responder reproduced the review finding. The ordered invocation exited 1 with a usable partial AST. The retry exited 0 with an incomplete JSON object. Before the correction, the catalog returned `InvalidAstJson` and lost the ordered tree. With the correction, malformed JSON, a JSON object missing the catalog schema, and a second nonzero compiler exit all preserve the original `top` entry and source location. When neither invocation produces a usable result, the original `MissingOutput` and ordered compiler diagnostic are preserved. The catalog suite passed 50 tests, including compilation-unit guard recovery and ordered cross-file macros, with three scale cases explicitly ignored. [Failing responder](retry-red.log) · [Passing catalog suite](retry-green.log)

The rebuilt application had SHA-256 `f634f921a16f6f7475804387a93c6cdfb497bc71166bda313737dc3608d7b996`. Its four selected CTests passed. The xcb module closure run reported 87 checks, zero failures and one skip. Clicking **Import**, then the two module navigation actions in the rebuilt app again opened `child.sv` at 2:8 and `top.sv` at 1:19. The application exited 0. [Rust ABI rebuild](retry-rust-build.log) · [Qt rebuild and checks](retry-qt.log) · [Application replay](retry-product.log)

## Reproduction

Run the simulated compiler regression in the worktree with `cargo +stable test --offline --locked -p vd-deeplint --test catalog an_unusable_independent_retry_keeps_the_ordered_catalog_result -- --exact`.

For the tag comparison, unpack `git archive <tag>` into a scratch directory, copy [the probe](release_test.rs) to `crates/vd-deeplint/tests/filelist_release_regression.rs` inside it, and supply absolute paths for `VEDIT_QA_FIXTURE` and `VEDIT_SLANG`.

```sh
cargo +stable test --offline --locked -p vd-deeplint --test filelist_release_regression -- --nocapture
```

For the compiler control, run both commands from the fixture directory.

```sh
"$VEDIT_SLANG" --show-parsed-files --ast-json independent.json --ast-json-source-info -F sources.f
"$VEDIT_SLANG" --single-unit --show-parsed-files --ast-json single.json --ast-json-source-info -F sources.f
```

For the native reproduction, launch built `vedit-app --state-dir <empty-state-directory> <absolute-fixture-path>/sources.f` with Slang available and `QT_QPA_PLATFORM=xcb` under Xvfb. Click **Import**. On the fixed build, right-click the `child` row and choose each navigation action separately.

## Limits

The reporter’s HDL and filelist were unavailable. The fixture isolates one mechanism that reproduces the reported behavior across the two release tags. The retry covers projects that elaborate successfully in independent mode after an ordered compiler error. A clean ordered elaboration can intentionally hide declarations through shared macros and continues to define that project’s visible catalog. The tested consumers were project filelist import, module/instance navigation and the diagnostics dependency handoff. The application build used the catalog CLI with language-server binaries absent.
