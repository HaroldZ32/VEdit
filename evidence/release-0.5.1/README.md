# VEdit 0.5.1 release evidence

Preparation checks on 2026-11-30 UTC used the release checkout based on `2a620f5dd97c5ea5d5430a45469034d0e4be0caf`, with the 0.5.1 metadata and documentation changes applied. The previous release was `v0.5.0` at `144acadab77cb45d1bd680beeee0108bedc21f21`. Its preparation commit `80ff10cbe46106c74785636434b3c028037776ad` established the version locations. Its smoke fix `edfb00756dd3516854f7512e6489ea9d77636f82` made the Qt smoke program read the root CMake project version.

| Preparation check | Observed result |
| --- | --- |
| `bash scripts/ci-qt6.sh version` | `0.5.1`, exit 0 |
| `cargo +stable metadata --locked --offline --format-version 1` | Cargo 1.99.0 resolved 217 packages. All 11 workspace members returned `0.5.1`. The lockfile diff changed those 11 workspace versions. The registry entries for `heck`, `sourceview4` and `sourceview4-sys` resolved at `0.5.0`. |
| `bash build/gates/docs.sh` | `[docs] PASS: README.md docs/BUILD.md docs/USER_GUIDE.md THIRD_PARTY_NOTICES.md` |
| `bash build/gates/lrelease.sh` in the cached Qt6 image | 1,900 finished, 0 unfinished, 0 untranslated. The generated catalogue was 210,202 bytes, SHA-256 `ad00c4ef851f71e6670bd99db0a541144ec4734f44d4a45af69a788309aec20e`. |
| `cargo +stable fmt --all -- --check` | Exit 0 |
| `cargo +stable test --locked --offline -p vd-config --test project_define_precedence` | 1 passed, 0 failed |
| `cargo +stable test --locked --offline -p vd-ffi --test abi --test abi_batch` with `VEDIT_SLANG` set to the hash-checked local tool | `abi` 21 passed and `abi_batch` 12 passed, 0 failed. Both assert C ABI version 3. |
| `cargo build --locked --offline -p vd-ffi --release -j 4` | Built the 0.5.1 Rust archive in the cached pinned Rust image, exit 0 |
| `cmake --build /work/qt --parallel 5 --target vedit-app vedit-m0-smoke` | All 215 Ninja steps completed in the cached pinned Qt6 image. Root and standalone terminal CMake caches both reported `CMAKE_PROJECT_VERSION:STATIC=0.5.1`. |
| Offscreen `vedit-app --version` and `vedit-m0-smoke --version` | Exact output `vedit-app 0.5.1` and `vedit-m0-smoke 0.5.1`, both exit 0. The About dialog reads the same product application version. |
| `ctest --test-dir /work/qt -R '^vedit-m0-smoke$' --output-on-failure` | 1 passed, 0 failed |
| Offscreen `vedit-app --selfcheck-ffi crates/vd-ffi/tests/fixtures/project` | `FFI-ABI-SELFTEST ok=1 checks=20 failures=0` |
| `git diff --check` | Exit 0 |

See [selected command output and binary SHA-256 hashes](preparation.log). The build used network-disabled containers mounted at `/vedit-build` with a read-only checkout and scratch build and state directories. The Rust image was `vedit-build:local` (`sha256:0798e93a6d3026424dfcda486014462298474a3e773e448e31856028f921a0e0`). The Qt image was `vedit-qt6-build:local` (`sha256:809c8072ac65be85a15bfc010400f1a0b2cffa10966cfebd4e7dcd0b418360c1`), with Qt 6.10.2, KF6 6.24.0 and tree-sitter 0.25.9. The Qt configure used Ninja, `-DCMAKE_BUILD_TYPE=Release`, `-DVEDIT_RUST_FFI_LIB=/work/libvd_ffi.a` and `-DVEDIT_RUST_FFI_INCLUDE=/vedit-build/crates/vd-ffi/include`. The smoke and product checks ran with `QT_QPA_PLATFORM=offscreen` and `VEDIT_NO_ENV_AUTOCAPTURE=1`.

The first Rust ABI run had one failure with executables in temporary storage and no Slang fallback available. Its isolated control also failed. `VEDIT_SLANG` set to the SHA-256-checked `build/slang/out/slang` supplied the fallback and the same test passed. This is the existing fixture's expected resolution path after its deliberate explicit-path miss.

The [release notes](../../docs/releases/0.5.1.md) cover the changes in PRs #28–#30, the ABI 3 header requirement for revision-detail consumers, and the three Linux x86_64 package names. Local preparation checks cover source and the selected build targets. The release PR and annotated tag each trigger full CI and package checks. Public package verification uses the published assets and matching `SHA256SUMS`.

## Hosted verification

- [PR certification and merge-test package hashes](pr-certification.md)
- [Tag publication, public hashes and rendered homepage](publication.md)
