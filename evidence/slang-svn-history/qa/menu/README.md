# Independent verification of both SVN comparison menus

PASS for T15 at `33f687c`, tested in the integrated product revision `635539f5edea171f68060c0699a1df03d34d2711`. The full app SHA-256 was `d9b7bbbd12246cc9e3097387feacca67c534ee541b27cd52a4a864114c24a1e1`. Its FFI archive SHA-256 was `99d24c185be347c6ff6ddcc37eba7d1f546703e388dbac222bfd5624b00487ba`. The integrated SVN workbench executable SHA-256 was `0de8b49878bd5459fb495b5fe3519de8ab4a34f562bfd89c58b425190327eb43`. Both native suites ran with real `svn` and `svnadmin` 1.14.5, Qt 6.10.2, KF6 6.24.0, the pinned Qt image and Xvfb/xcb. Both English and Simplified Chinese exited 0. [English output](integrated-native-en.log) · [Chinese output](integrated-native-zh.log)

## Mixed-revision proof

The independent verifier changed only the test fixture, then linked against the integrated product libraries. It used real `svn info` to confirm **working-copy directory r1, file BASE r3, repository HEAD r4**, and `svn cat` to confirm different BASE and HEAD texts. The same file had distinct dirty disk and live unsaved contents. The independent verifier waited for the calculated diff before taking each screenshot. Its SHA-256 was `6eb7db6f576bed6ba7b3338dc5c2a6995b622f63034886b51cb1fe2601a5566f`. Both locales passed with zero failures. [Mixed English output](mixed-native-en.log) · [Mixed Chinese output](mixed-native-zh.log)

| Choice on both surfaces | Left pane | Right pane | Settled Chinese captures |
| --- | --- | --- | --- |
| 与 BASE 比对 | r2 `selected_revision` | File r3 `pristine_base`. Repository HEAD r4 contains `repository_head`. | [File History](file-base-zh.png) · [Project History](project-base-zh.png) |
| 与改动前比对 | r1 `previous_revision` | r2 `selected_revision` | [File History](file-before-change-zh.png) · [Project History](project-before-change-zh.png) |
| 与当前文件比对 | r2 `selected_revision` | Matching `live_buffer`, including a different editor active in Project History. A separate Project History check used `dirty_disk` with the editor closed. | [File History](file-current-zh.png) · [Project History](project-current-zh.png) |

Right-click opened the three visible actions. Opening and dismissing the popup preserved the editor, active tab, tab count and status. The English suite passed the existing Project History double-click assertions and rejected delayed results for stale file, row and workspace selections. The separate absent-BASE case disabled its action. The three menu labels and pane contents are readable in the captured sizes. Parts of the shared editor status strips are clipped at the narrow comparison size. [File History popup](file-history-menu-zh.png) · [Project History popup](project-history-menu-zh.png)

## Integrated language smoke

Actual X11 input on the same full app resolved standalone `active.sv` to `probe_child.sv` and filelist `top.sv` to `leaf.sv`. Both unsaved edits triggered `didChange` and the visible slang `expected a declaration name` diagnostic. Undo left both fixtures clean and both app runs exited 0. The exact integrated app passed all 20 C ABI checks. The separate real-server T17 checks covered switching between multiple loose tabs, their unopened dependencies, and native build preservation. [X11 summary](integrated-x11-summary.log) · [Standalone screenshot](integrated-standalone-unsaved.png) · [Filelist screenshot](integrated-project-unsaved.png) · [C ABI](ffi-abi-smoke.log) · [T17 focused output](../final-followups/loose/focused-real-server.log)

## Reproduce

Follow the [pinned Qt and SVN recipe](../../svn-popup/README.md) in the workspace at `635539f`, and run the integrated `vedit-svn-workbench-selftest` in both locales. Use the exact Chinese catalogue SHA-256 `b43442cf304aadd1ef8f32fdf53558093653d50953298386f33eede9718d2a59`. The native test sends the Qt context-menu event and real Qt popup keyboard events to the displayed widgets, then checks both live KTextEditor documents. The independent session mounted the checkout read-only and used `timeout --kill-after=2s 45s stdbuf -oL` around each run.

For the stronger mixed fixture, prepare a writable scratch directory from the checkout root. These commands use product object files from the already configured, pinned Qt build.

```sh
out=evidence/slang-svn-history/qa/menu
scratch=target/slang-svn-history-qa/mixed-repeat
mkdir -p "$scratch"
git show 635539f:src/app/svn_workbench_selftest.cpp > "$scratch/svn_workbench_selftest.cpp"
patch "$scratch/svn_workbench_selftest.cpp" "$out/mixed-revision-fixture.patch"
cp "$out/link-probe.py" "$scratch/link-probe.py"
```

Inside the pinned container with the project at `/vedit-build`, stage the two Ninja command lines and build only the fixture translation unit, then run `vedit-svn-qa` in each locale with the same real SVN and Xvfb environment.

```sh
scratch=/vedit-build/target/slang-svn-history-qa/mixed-repeat
ninja -C /vedit-build/target/qt6-build -t commands vedit-svn-workbench-selftest \
  | awk '/svn_workbench_selftest.cpp.o/ {print}' > "$scratch/build.commands"
cd /vedit-build/target/qt6-build
python3 "$scratch/link-probe.py"
timeout --kill-after=2s 45s stdbuf -oL "$scratch/vedit-svn-qa"
```

The [native slang helpers](repro/README.md) provide the direct, wire and X11 reproduction without relying on ignored source files. For the ABI smoke run the copied app with `QT_QPA_PLATFORM=offscreen` and `--selfcheck-ffi /vedit-build/crates/vd-ffi/tests/fixtures/project` in the pinned image.

The T15 verification loop recorded PASS as `rec-20261130T100017-f22adf`. `bun run verify:docs` produced the frozen documentation receipt `ev-20261130T095444-b98fb8`. The independent `build/gates/lrelease.sh` compiled the exact integrated revision's catalogue to matching bytes with 1,909 finished, zero unfinished and zero untranslated. The translation gate was run directly in the pinned image because this loop's predefined table lacks `lrelease`. The full repository gate was not rerun for T16. [Translation output](lrelease.log)
