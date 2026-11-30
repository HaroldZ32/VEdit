# Standalone slang configuration and navigation

T13 exercised the normal Rust standalone session entry point with packaged slang-server `0.3.1+`, SHA-256 `134f4d0b495bb271bf701b109346ee0b28a348da4388cc408e0b85c191b66459`. The shared checkout HEAD was `2a620f5dd97c5ea5d5430a45469034d0e4be0caf`. The red run used the in-progress scope candidate before T13 edits. The green run used the shared working tree with T2’s session changes and T13’s configuration and discovery changes. Each test created its own temporary project and Slang home.

| Case | Before T13 | After T13 |
| --- | --- | --- |
| Standalone directory with 256 and 257 immediate entries | Ready in both cases. Adjacent navigation succeeded at 256 entries and returned no location at 257. | Ready in 30–46 ms with one open document in both cases. The intended adjacent file resolved, the nested decoy returned no locations, and a buffer-only edit reported `expected ';'` with an unchanged process and unchanged disk file. The final test replaces the 257th entry with a decoy that shares the real child’s filename stem. |
| User-selected index with an external relative root and a workspace-relative exclusion | The selected definition returned no location. | The selected definition resolved. The configured exclusion and the unrelated enclosing workspace tree returned no locations. |
| Explicit relative native startup build and `-F` with relative `-v` and `-y` inputs | The outline lacked the native build macro. | The outline showed `logic [11-1:0]` and the real server logged a single `Creating ServerDriver with 3 trees` after loading the active file and both library inputs. A dummy empty build-context push left this native compilation active. |

The fallback reads at most the first 256 KiB of the active file and considers 64 distinct referenced names. It checks four exact adjacent extensions per name. A small directory can also match a differently named definition by checking at most 256 immediate entries. Each checked HDL file contributes at most 16 KiB of text to discovery. An explicit native index continues to direct the server’s indexing work. A separate scope test with 7,417 generated nested files still passed, including navigation to a differently named adjacent file.

Native library inputs are covered through real full-compilation startup. The pinned server’s shallow navigation consults its index, so the separate index fixture supplies the navigation proof. The fixtures exercise source references already present on disk when standalone discovery runs. The follow-up edit tests live diagnostics. `buildPattern` path rebasing is implemented, and waveform-driven build selection was outside these runs. Native build startup reached Ready in about 3.02 s on this fixture.

## Reproduction

```sh
export CARGO_HOME="$PWD/target/trace-cargo-home"
export VEDIT_SLANG_SERVER="$PWD/packaging/runtime/out/slang-server-cache/extract/slang-server"
export VEDIT_SLANG="$PWD/build/slang/out/slang"
cargo +stable test --locked -p vd-lsp --test slang_standalone --offline -- --nocapture --test-threads=1
cargo +stable test --locked -p vd-lsp --offline -- --nocapture
cargo +stable clippy --locked -p vd-lsp --offline --all-targets -- -D warnings
```

All 86 tests in the `vd-lsp` suite passed. Strict Clippy and the scoped rustfmt check passed. [Red run](red.log) · [Focused green run](green.log) · [Full crate test log](vd-lsp.log) · [Clippy log](clippy.log)
