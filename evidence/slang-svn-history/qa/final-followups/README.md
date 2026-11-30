# Independent menu and loose-editor verification

## SVN comparison popup

The native verifier SHA-256 was `82340557e0100391cc49e77e4c944c64eb9a196ab5ce7afe9292d877b56fd0b0`. Its Simplified Chinese Qt catalogue SHA-256 was `b43442cf304aadd1ef8f32fdf53558093653d50953298386f33eede9718d2a59`. Fresh independent runs copied and verified these artifacts, then used real `svn` and `svnadmin` 1.14.5, Xvfb/xcb, and the pinned Qt image. Both locales exited 0. The independent `lrelease` script built the same catalogue bytes with 1,909 finished entries, zero unfinished and zero untranslated. [English output](svn-popup/native-en.log) · [Chinese output](svn-popup/native-zh.log) · [Catalogue gate](svn-popup/lrelease.log)

Both menus displayed `与 BASE 比对`, `与改动前比对`, and `与当前文件比对`. Escape closed either popup without opening an editor or changing the active editor. The local SVN fixture used five distinct texts, with known revision and working-copy identities. [File History popup](svn-popup/file-history-menu-zh.png) · [Project History popup](svn-popup/project-history-menu-zh.png)

| Popup action | Left side | Right side | Captures |
| --- | --- | --- | --- |
| Compare with BASE | Selected r2 `selected_revision` | File's own r3 pristine `pristine_base` | [File History](svn-popup/file-base-zh.png) · [Project History](svn-popup/project-base-zh.png) |
| Compare with before change | Predecessor r1 `previous_revision` | Selected r2 `selected_revision` | [File History](svn-popup/file-before-change-zh.png) · [Project History](svn-popup/project-before-change-zh.png) |
| Compare with current file | Selected r2 `selected_revision` | Matching live editor `live_buffer`. A separate Project History check used `dirty_disk` when the file was closed. | [File History](svn-popup/file-current-zh.png) · [Project History](svn-popup/project-current-zh.png) |

The Project History live-buffer check kept a different editor active. Files with no working-copy BASE disabled that option. The English run also passed delayed stale-row and stale-workspace checks and existing Project History double-click coverage. Comparison screenshots show the editor documents during diff calculation. The narrow shared comparison widget clips parts of its editor status strips, while the labels and source text above remain readable.

To reproduce, use the [pinned native commands](../../svn-popup/README.md) with `/svnqa/vedit-svn-workbench-selftest` and `/svnqa/catalogs` from the frozen hashes. The independent run held a read-only mount of the project, wrote per-locale captures in scratch and used `timeout --kill-after=2s 45s stdbuf -oL /svnqa/vedit-svn-workbench-selftest`. The verifier exercises Qt's context-menu and keyboard delivery on real xcb widgets and checks the actual KTextEditor documents. For the catalogue, run `bash build/gates/lrelease.sh /svnqa/catalogs/candidate-vedit_zh_CN.ts` in the pinned image.

## Standalone loose tabs

An independent run of the frozen `slang_standalone` test executable SHA-256 `538508e2caadeef4e1ca549f362ccccb4c2ee666ccb4659d4e1361a68401012f` used the packaged slang-server hash from the [environment record](../../environment/README.md). All four real-server tests passed. On one process, `top.sv` resolved `child.sv`, switching to `aux.sv` resolved `aux_child.sv`, and returning to the original file still resolved `child.sv`. The nested decoy remained excluded. The native startup build retained width 11 and a single three-tree build after an empty context hint. An intentional context update then changed width to 17. [Focused real-server output](loose/focused-real-server.log)

Run the frozen executable with `VEDIT_SLANG_SERVER="$PWD/packaging/runtime/out/slang-server-cache/extract/slang-server"` and `VEDIT_SLANG="$PWD/build/slang/out/slang"`, then `timeout --kill-after=2s 60s target/slang-svn-history-qa/t17-real/slang_standalone --nocapture --test-threads=1`. The executable deliberately keeps the test process isolated with generated fixtures and temporary slang state.
