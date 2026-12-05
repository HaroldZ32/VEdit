# Native author SDK retirement evidence

The plugin-system worktree used base `9bbe082240ffac77207744dc358810fa6564be52`. Retirement removed 21 files covering the public C header, the Rust SDK and its separate Cargo workspace, the native examples, and the SDK's ABI tests. The base release gate now checks for absence of the optional `vedit-scala` entrypoint alongside the previous file exclusions.

| Check | Observed result | Evidence |
| --- | --- | --- |
| `git diff`, `git grep`, and `bash scripts/package-plugin-sdk.sh 0.6.3-retirement OUTPUT` | All 21 obsolete files were removed and no active tracked sources reference them. The rebuilt archives contain the protocol checker, catalog, guide, Python helper, and one template. The internal `crates/vd-ffi` tree matches `HEAD`. | [Inventory](inventory.log) |
| Packaged `AppRun --vepk pack` for unversioned native and schema 2 native-field manifests | The AppImage rejected both inputs and wrote no archive. | [Packaged rejection log](packaged-rejections.log) |
| AppImage `--selfcheck-ffi crates/vd-ffi/tests/fixtures/project` with the offscreen backend | The existing product C ABI selfcheck reported `ok=1 checks=20 failures=0`. | [Product FFI log](product-ffi.log) |

The packaged checks above used candidate SHA-256 `798c653f55c7159a189468affcaf2bf351e983670c211af0a8211b516dd57b57`. The pre-rebuild regression reproduced an empty manifest that the previous CLI accepted. On the final candidate, SHA-256 `a5338d7b6f2f6546b30fea6b3278b48a3859c57d801227d0738dee7986073286`, the package CTest passed. The packaged CLI validated all three new providers and rejected the prior Scala archive's native manifest fields. [Pre-rebuild regression](vepk-regression.log) · [Final focused CTest](../../unified-plugin-candidate/sealed-focused-ctest.log) · [Final packaged CLI](../../unified-plugin-candidate/sealed-packaged-cli.log)
