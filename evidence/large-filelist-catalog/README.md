# Catalog coverage after nested filelist import

`<worktree>` replaces the host checkout's absolute path in the logs. `/vedit-build` is the fixed container mount. Paths under `/tmp` belong to generated test fixtures.

The catalog in `v0.6.1` (`b51ed893be10a5192402159cc3aa5f483e41003d`) elaborates the imported source set using Slang's separate compilation units. `669be73cd0e33e7465643d7ff3ddc0e4e3ccc3d1`, present in `v0.6.2`, added `--single-unit` so an earlier source's macros can expand later sources. PR #61 (`ab67bd8e34e8aff6a636b6e49d77e2af5a95413c`) retries with separate units only after an ordered compiler exit of 1. A guard can hide unreferenced module declarations and still let Slang exit 0. That case uses a smaller AST and never triggers the PR #61 retry.

Both versions pin Slang v12.1 at `42710c788ce76cd08ce2080773e0b8286c428a05` and stream the AST with a retained-node budget. The catalog's 256 MiB message is appended after reading the stream and assigning the catalog modules. The legacy hierarchy report has a separate raw AST limit. No catalog size, retention or nesting limit changed in this repair. The Git diff for nested filelist parsing adds source fingerprints for detecting edits. The parser still resolves each nested list relative to the file that names it.

The patched catalog prefers the `v0.6.1` compilation mode. If the independent compiler reports errors or returns invalid AST JSON, the existing compiler runner can try the same configured file set in order, using the remaining time. A usable independent result from a clean run uses one Slang invocation. When both invocations report compiler errors, the catalog preserves a usable independent partial result. When both modes compile cleanly, the independent result defines the whole tree. Explicit project defines, include paths and declared libraries reach either mode. The importer recognizes `-f` and `-F`, `-D` and `+define+`, `-I` and `+incdir+`, `-v`, and `-y`. `--single-unit` is currently an unsupported filelist token. [Partial retry](partial-retry.md) · [Realtime compilation scope](realtime-catalog-scope.md)

## Rust regression

```sh
VEDIT_SLANG=/absolute/path/to/slang cargo +stable test --offline --locked -p vd-deeplint --test catalog catalog_keeps_guarded_roots_when_both_compilation_modes_succeed -- --exact
```

The new test uses Slang 12.1.0+0 with three primary sources. At `ab67bd8` the compilation succeeds and only `child` and `top` appear. With the patch the catalog also contains the guarded root. The `top` → `child` edge and the child's origin remain correct. The same assertions run with the default warning threshold and a one-byte threshold. An explicit `LOCAL_GUARD` project define excludes the guarded root in both cases. Existing tests cover cross-file macro ports, named tops, and a referenced guarded module. A simulated compiler additionally checks that one successful independent AST skips the ordered invocation and that an unusable retry does not discard an independent partial AST. [Failing regression](rust-red.log)

After installing the pinned Slang executable at the repository-relative path used by the rename self-test, `cargo +stable test --offline --locked -p vd-deeplint -p vd-config -p vd-ffi --no-fail-fast` passed 546 tests, with five explicitly ignored. The first run encountered a zero-byte bind-mount placeholder at that location. The rename test passed in isolation after restoration, then passed in the full run. Strict Clippy (`--all-targets -- -D warnings`) on the same three crates, `cargo +stable fmt --all -- --check`, and `git diff --check` passed. [Initial run](rust-green.log) · [Rename recheck](rust-slang-path-recheck.log) · [Full suite](rust-suite.log) · [Clippy](clippy.log)

## Built product

The patched Qt build uses `vedit-qt6-build:vepk-candidate-20261205` (`sha256:eef5d09cf639998ef7d3834fc8f9d41e71f1f947be1afa2f673e14b07fca1050`) and Rust 1.99.0 `+stable`. The SHA-256 of the linked `target/qt6-build/src/app/vedit-app` is `0769c456581ed9cca08f120905537f51de8c3d8aea5bb42f6c000d53520aad8b`. The Rust archive is `1e1357d97bf495e67f8f013b5bfe2fbe5e958160c4a3a4eae6d8873b500240a6`. The real Slang binary is `63cb60a05f6ca57f648b8e2ef6de61ee0a3132c1c9d481f831dba52388832252`. [Rust build](qt-rust-build.log) · [Qt build](qt-build.log)

The ABI smoke, filelist-open, catalog and native module-closure CTests all passed. The CTest command inside the build image was `ctest --test-dir target/qt6-build --output-on-failure --no-tests=error -R '^(vedit-app-ffi-abi-selftest|vedit-filelist-open-e2e|vedit-module-tree-catalog-test|vedit-module-closure-e2e)$'`. The reviewer also launched this development binary under Xvfb with the AppDir runtime libraries. Clicking **Import** on the 36-lane fixture loaded 1,178 files, displayed 1,179 catalog modules and allowed a normal exit. Final package validation has its own evidence. [CTest log](qt-ctest.log)

## Independent nested-filelist comparison

The reviewer ran the tagged and patched static archives on the same four-level nested filelists. Both baselines expanded the same ordered list of 1,178 primary files, include path, late project define and library. On the 36-lane fixture, both Slang invocations exited 0. The v0.6.1 catalog returned 1,179 modules and 1,178 edges from 640,878,388 AST bytes. PR #61 returned 646 modules and 645 edges from 276,325,625 bytes. Both exceeded 256 MiB. The candidate matched v0.6.1 using one invocation. The 145-lane candidate also matched v0.6.1 with 1,179 modules and 1,178 edges from 2,512,520,636 AST bytes. Its catalog process reached 453,944 KiB RSS, and the Slang process reached 5,568,564 KiB. The reviewer verified matching paths, definition owners, instantiated edges, source positions and reachable sources. The explicit nested filelist define suppressed the guarded modules in all three builds. [Independent comparison and reproduction](../large-catalog-parity/review/README.md)

The reporter's HDL, exact filelist and 5,383 MiB AST are unavailable. The generated fixture demonstrates the mechanism at the reported module counts and up to 2.4 GiB of streamed AST.
