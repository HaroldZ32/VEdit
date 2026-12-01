# Final incremental slang and native workbench verification

Tested product commit `1c71acf341abd670b784c90c250a28cf5a668d26`. App SHA-256 was `7ec01c42b5dbd0698e0849216d747dd4fe61488be3f3ac870b1fb433b804e88b` and the linked FFI archive SHA-256 was `424195eaa1afec18acac6764d39e2c4eeb6d196ec02d143df70664bab2c0c9ca`. The packaged slang-server was `0.3.1+`, SHA-256 `134f4d0b495bb271bf701b109346ee0b28a348da4388cc408e0b85c191b66459`. Exact product source and verifier artifact hashes are in the [identity log](source-and-binary-identities.log).

| Check | Independent observation |
| --- | --- |
| Real X11, new unsaved reference | Typed `loosenew u();` into a plain standalone editor. Once Qt delivered `didChange`, F12 missed the initial index, sent one watched-file event and retried on the same server session. It opened the previously unseen sibling `oddname.sv`. Source disk SHA-256 remained `164b55470eea99eac9f00e03edc0805b641c9d831459ddcac707406405298869`. [Wire trace](native-unsaved-settled.log) · [Screenshot](native-unsaved-definition.png) |
| Real X11, new saved reference | In a separate directory with 260 unrelated HDL siblings, typed `savednew v();` and pressed Ctrl+S. The disk digest changed; F12 used one watched-file event and a retry on the same server session to open `savednew.sv`. Process exited 0. [Wire trace](native-incremental-initial.log) · [Screenshot](native-saved-definition.png) |
| Scoped standalone real-server suite | All five tests passed. The explicit external index resolved its intended file and returned no locations for excluded or unrelated names. A native startup build retained one three-tree compilation and width 11 after an empty context hint. An explicit context update changed width to 17. The suite also verified same-process tab navigation, 256- and 257-entry boundaries, a hidden nested decoy, and both unsaved and saved navigation. [Rust output](standalone-rust.log) |
| Published heavy reproducer | The linked 65-file project contained 10,500 declarations in each of 62 generated children. The settled project opened one document, applied build configuration in 13,304.45 ms, and returned one outline result in 39.23 ms. The intended missing-module diagnostic remained present. The app and the real server shut down normally at the end of the 38-second app run. [Native output](product-heavy.log) |
| Published standalone stress and exact app ABI | With 7,417 unrelated files, the isolated standalone server initialized in 2.90 ms and returned outline in 0.65 ms. The app exited 0. The exact app C ABI smoke passed all 20 checks. [Native output](product-heavy.log) |
| SVN on the final build | The relinked Qt/xcb workbench test and real SVN 1.14.5 passed the File and Project History menus in English and Chinese. All three choices, dismissed popup and comparison sides passed, including a nonactive editor's buffer. The Chinese catalogue rebuilt to matching bytes with 1,909 finished, zero unfinished and zero untranslated entries. [SVN outputs](svn-smoke.log) · [File History](file-history-menu-zh.png) · [Project History](project-history-menu-zh.png) |

In the initial unsaved attempt, Ctrl+S was deliberately omitted and F12 was sent 35.30 ms before the edited-buffer `didChange` frame. That request returned no location. The settled rerun above sent F12 after `didChange` and resolved correctly. Both unsaved navigation probes left the source buffer dirty and were terminated at the runner's hold margin. The disk digest remained unchanged in both. [Initial native trace](native-incremental-initial.log)

## Reproduction

Run the [published workload commands](../../reproduce/README.md) in the pinned Qt container. Use the immutable app `7ec01c42…`, exact packaged server, `python3 -B workload.py "$work/threshold" 7417 65 10500 60`, project hold `38000`, standalone hold `13000`, and two CPUs and 3 GiB. For the C ABI smoke use `QT_QPA_PLATFORM=offscreen` and `--selfcheck-ffi /vedit-build/crates/vd-ffi/tests/fixtures/project` with isolated HOME and XDG state.

The focused standalone suite used the frozen Rust executable SHA-256 `f4ec51fafe1028d0656ffdaddd82d5032efb50b8a51c885d27f65f6fa52977d5`. Set `VEDIT_SLANG_SERVER` and `VEDIT_SLANG` to the packaged server and pinned compiler paths, then run `timeout --kill-after=2s 45s <frozen-slang-standalone> --nocapture --test-threads=1`. The equivalent build entry is `cargo +stable test --locked -p vd-lsp --test slang_standalone --offline -- --nocapture --test-threads=1` with the repository's cached dependencies. [Build setup](../../loose/README.md)

For the interactive case, use the [X11 helper environment](../menu/repro/README.md), including the host XTest library mounted at `/xtst.so.6`. Under the scratch mount `/qa`, create the following fixtures. Run the scratch native launcher from the helper recipe to open each fixture using the final app. Then invoke the included `incremental-keys.py` on that same display with `VEDIT_EDITOR_CLICK=570,165 VEDIT_INPUT_SETTLE_SEC=1.3`. Use `unsaved` or `saved` to select the case. The input driver types into the actual editor and presses F12. Use the wire trace to confirm edit delivery preceded that request.

```sh
for mode in unsaved saved; do
  root=/qa/incremental-$mode/standalone
  mkdir -p "$root/nested"
  printf 'module usertop;\n\nendmodule\n' > "$root/active.sv"
  printf 'module unreachable; endmodule\n' > "$root/nested/decoy.sv"
done
printf 'module loosenew; endmodule\n' > /qa/incremental-unsaved/standalone/oddname.sv
printf 'module savednew; endmodule\n' > /qa/incremental-saved/standalone/savednew.sv
for i in $(seq 0 259); do
  printf 'module noise%s; endmodule\n' "$i" > "/qa/incremental-saved/standalone/noise$i.sv"
done
bash /qa/run-native.sh /qa/bin/vedit-app /qa/incremental-unsaved standalone live-unsaved 8500 &
sleep 2
VEDIT_EDITOR_CLICK=570,165 VEDIT_INPUT_SETTLE_SEC=1.3 python3 /qa/incremental-keys.py unsaved
```

For SVN repeat the [native menu environment](../menu/README.md) with `timeout --kill-after=2s 45s stdbuf -oL /qa/bin/vedit-svn-workbench-selftest` in each locale. Set `VEDIT_SVN_ZH_CATALOGS=/qa/catalogs` for Chinese. The catalogue gate ran `bash build/gates/lrelease.sh /qa/catalogs/release-vedit_zh_CN.ts` against the file from this exact commit.

The T21 verification loop recorded PASS as `rec-20261130T102432-a296f4`. The loop's predefined `docs` gate receipt is `ev-20261130T102037-d8b528`. It covers the project documents. The real Rust tests, exact app, and translation checks ran separately. The full repository gate was not repeated. The T16 mixed-revision acceptance and earlier project-closure baseline remain in their own records. [T16 results](../menu/README.md) · [Earlier linked-project results](../integrated-51396557/README.md)
