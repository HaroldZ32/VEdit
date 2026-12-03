# Bounded trace queries verification

## Source integrity

The final Rust and Qt source manifests passed `sha256sum --strict --quiet --check` against the local candidate checkout. Both commands exited 0. The Rust manifest matched 55 files and the Qt manifest matched 60 files.

The candidate had 26 staged paths relative to local `origin/dev`. The manifests cover all 21 changed production paths (17 Rust and ABI, 4 Qt and translations) and four of the five test-only paths. `crates/vd-deeplint/tests/hierarchy.rs` is outside the source freeze.

## Recorded test results

- The final AppImage passed 15 XCB cases under Xvfb through its extracted `AppRun`. The direct and boundary suites cover F7/F9 jumps, hop-10 continuation, and the 256-endpoint limit. The image SHA-256 matched before and after each case. [XCB log](packaged-xcb.log)
- The separate C ABI runner linked the final `libvd_ffi.a` and used the same Slang binary bytes as the package. All 13 cases exited 0 and recorded `passed=true`, including the UTF-16 location stress case. [ABI log](c-abi.log)

The final Linux x86-64 AppImage `VEdit-local-trace-10hop-x86_64.AppImage` was rehashed with SHA-256 `6c2e47c8e99ccda0ba8b9430599bcf15b8771054dfc7457faa5f329cb17b9813`. The ABI archive `libvd_ffi.a` was rehashed with SHA-256 `c3b36746ba92b7b713d525900fd6836e1da293b00fda2acae9461546f85e16f5`.

These are previously recorded runs on synthetic fixtures. Direct FUSE launch, CentOS 7 execution, and cross-host performance were outside their coverage.
