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

## Two adjacent tabs

T17 reproduced both failures in the shared checkout at `59384f87c5d65c20ec56ba38b27bfd91f6dce265` with the same packaged server. With `top.sv` and `aux.sv` open, definition requests for their distinct unopened children returned no locations. An empty context push also added an unexpected four-tree compilation after the native three-tree startup and removed the native width macro. [Pinned red run](t17-red.log)

The revised discovery checks the saved prefixes of up to 64 same-directory tabs. The session has a shared 1 MiB source-read limit, up to 256 KiB per tab, and shares 64 distinct names across tabs. The existing 16 KiB candidate prefix and 256-entry directory cap apply once to the union. An initial empty hint preserves the configured startup build or Explore mode. Explicit nonempty context and authoritative filelist contexts continue through the normal generated-file path.

With one server PID, `top.sv` resolved its differently named `child.sv` before switching, `aux.sv` resolved its conventional `aux_child.sv` after switching, and `top.sv` still resolved `child.sv` on return. The unrelated nested module was absent. A separate two-tab fixture retained width 11 and exactly one native startup compilation after the empty hint, then changed to width 17 on an intentional context push. The four focused cases and all 229 `vd-lsp` and `vd-ffi` tests passed. Strict Clippy also passed. Run the earlier reproduction commands with both `-p vd-lsp -p vd-ffi` for the broader crate checks. [Pinned green run](t17-green.log) · [Rust suite](t17-rust.log) · [Clippy](t17-clippy.log)

The pinned Qt rebuild and the same focused selection passed all 11 CTests in 65.99 s. The direct native slang context executable passed 11 checks and the filelist authority test recorded `LOOSE pass=1` with `loose/child.sv` as the exact target after changing workspace. The Qt 6.10.2 and KF6 6.24.0 build used the `target/qt6-build.lock` wrapper, followed the [pinned build instructions](../environment/README.md), and selected the tests listed in the [slang verification record](../slang/README.md).

At the end of the build and checks, the integration HEAD was `33f687c2963ecae67be4b2d743543c274a85e71e` plus the T17 working-tree changes. The three T17 source hashes were `422c69617798605188cdfa6810107b26e2f1dd5189bbb27d4ab6f1a364814f0d` (`session.rs`), `590822c58e7f9dbebfd83fb2473cefbcbb5b7618b7d6f39c170801c0a9a22be6` (`slang_project.rs`) and `2ad3f2743ad4e3053a159425f9e5f334646717aaaad55b976cad5a5aa3abce5a` (`slang_standalone.rs`). [Build output](t17-build.log) · [Qt test output](t17-qt.log) · [App and FFI hashes](t17-binaries.log)

## References typed after startup

T20 compared the pre-scope `2a620f5d` Rust session with `635539f5` using the same packaged server. An unsaved new reference resolved immediately in the original implicit index. The scoped session returned no result, including after saving, while the already indexed control still resolved. A direct protocol test with actual `didSave` reproduced the same miss and showed that a single `workspace/didChangeWatchedFiles` event for the exact sibling restores navigation on the existing connection. Both folder sizes showed the same behavior.

T21 retries a definition miss once in default loose Explore mode. It reads the tracked buffer with the existing UTF-16 conversion, checks that the caret is on a referenced name, and uses the startup scanner’s exact filenames and bounded immediate directory fallback. It only sends events for matching sibling definitions outside open buffers. The lexical check reads at most 256 KiB of the tracked buffer without copying the whole document, and the last 64 searches are remembered by document version and server generation to avoid repeated directory scans. Explicit Slang index, build, authoritative filelist and generated build contexts keep their own scope. Verible does not use this path.

The pinned test checks an already indexed definition, a newly typed module with a differently named file in the small folder, a newly typed conventional filename with 260 unrelated HDL files, and a missing module whose only definition is in a nested directory. It includes a supplementary Unicode character before the new reference and verifies the same PID and the unchanged on-disk content before saving. The pinned server itself has a preexisting column quirk immediately after a supplementary character, so the test places the caret inside the identifier. The scoped native build and explicit external index continue to exclude unrelated siblings. Five focused tests, 230 combined Rust tests and strict Clippy passed. [Red regression](t21-red.log) · [Pinned green run](t21-green.log) · [Rust suite](t21-rust.log) · [Clippy](t21-clippy.log)

The pinned Qt rebuild used the shared lock and the same 11-target selection as T17. All 11 CTests passed in 65.29 s. The direct native slang context also passed all 11 checks. The build used `0cb9e212b566eb5fedea9e0f57fcbada50e02e14` plus these T21 edits. The tested app SHA-256 was `7ec01c42b5dbd0698e0849216d747dd4fe61488be3f3ac870b1fb433b804e88b` and the FFI archive SHA-256 was `424195eaa1afec18acac6764d39e2c4eeb6d196ec02d143df70664bab2c0c9ca`. [Build output](t21-build.log) · [Qt integration tests](t21-qt.log) · [Binary hashes](t21-binaries.log)
