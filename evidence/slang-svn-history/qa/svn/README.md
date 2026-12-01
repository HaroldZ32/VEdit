# Independent SVN history verification

Tested SVN implementation `d02841fe56b7bf310522e5f1abbb244f36217e34`. The focused `vedit-svn-workbench-selftest` SHA-256 was `07ccf0cdd6a9cdcb23bcb65f9d04d071db2fc06da8ad76fd4dfc95cdb51ebf18`. The Chinese message catalog SHA-256 was `9d059279768bbdcd7354300e9e927768023dedfd7a3e0684ca29222355c325f5`. Both match the committed candidate's build evidence. The tests ran under Xvfb/xcb with Qt 6.10.2, KF6 6.24.0 and real SVN and `svnadmin` 1.14.5 in the pinned image. The fixture used a disposable local `file://` repository and distinct SVN revisions.

| Surface and action | Left pane | Right pane | Evidence |
| --- | --- | --- | --- |
| English File History, selected revision against working copy | `base_a` | Live `editor_unsaved`, then a deliberately empty buffer in a separate test | [Native checks](native-en.log) · [File History](file-history-en.png) |
| English File History, compare with previous revision | `base_a` | `selected_ui` | [Comparison](file-history-revision-change-en.png) |
| Chinese File History, click `与工作副本比较` | `base_a` | Live `zh_nonactive_unsaved` | [Qt click checks](qt-clicks-zh.log) · [Comparison](file-working-zh.png) |
| English Project History, double-click a changed file | `before_modify` | `after_modify` | [Native checks](native-en.log) |
| English Project History, `Compare With Current` on a different file from the active editor | `after_modify` | The matching nonactive live buffer `other_unsaved` | [Qt click checks](qt-clicks-en.log) · [Menu](project-menu-en.png) · [Comparison](project-nonactive-en.png) |
| Chinese Project History, `与当前比较` on a different file from the active editor | `base_a` | The matching nonactive live buffer `zh_nonactive_unsaved` | [Qt click checks](qt-clicks-zh.log) · [Menu](project-menu-zh.png) · [Comparison](project-nonactive-zh.png) |

Both locale runs exited 0 with `SVN-WORKBENCH failures=0`. The English workbench covered active-file changes, no manual SVN target, untitled/untracked transitions, a clean and a [dirty disk file](project-dirty-disk-en.png), added/deleted paths, a subdirectory checkout, missing checkout and stale replies delayed by a relay to the real SVN process. The separate File Compare and SVN Workspaces binaries exited 0, and the Workspace VCS test passed 694 checks. [Focused regression output](focused-regressions.log)

At the captured widths, both File History comparison labels fit inside their buttons and both Project History actions fit in their menus. The narrow Chinese comparison captures show clipped editor status strips at the bottom of the shared comparison widget. The changed action labels and pane content remained readable. [Chinese File History](file-history-zh.png) · [Narrow comparison](project-nonactive-zh.png)

## Reproduction

Run the native English and Chinese commands in the [candidate build recipe](../../svn-qt/README.md), using the two pinned identities above. This independent rerun used immutable copies from the shared build, mounted the checkout read-only, and used separate capture directories. It did not rebuild the production code.

The supplemental Qt click verifier extends a scratch copy of the `d02841f` test. `ninja -t commands vedit-svn-workbench-selftest` supplied the compiler and linker arguments. Only that test translation unit was compiled into scratch and relinked against the existing app-shell, editor, VCS and FFI artifacts. The verifier selected revision rows, buttons and menu items with Qt mouse and context-menu events on the real xcb widgets. It checked both editor documents and the right-side buffer identity. This was Qt-level interaction, with no OS mouse injection. The compiled verifier SHA-256 was `9bb1bf8d8991a7ddf0295879da90d1097547255284b076bef13bc978981f7c5e`. Source and build helpers are in ignored `target/slang-svn-history-qa/svn-d02841f/independent/`.

The first supplemental Chinese run used an English-only comparison readiness message. It timed out while waiting for that message despite opening the comparison. The scratch verifier then accepted the localized difference status and both side checks passed. No product source or shared build output changed during this supplemental verification.
