# PR 48 integration verification

## Repaired source

The tested product commit is `5c9ba41814ef1dd2d77967f62f9742e5d15a8ec3`. The source diff matches the build input. The AppDir contains the exact Qt executable and a byte-identical copy of the embedded user guide.

| First-run finding | Repaired result |
| --- | --- |
| Edge drop lost the expected pane topology | The dev tab-drag test now asserts collapse of the emptied source and checks the surviving order and dirty editor. Nonempty and same-pane controls passed. |
| RM2 project-switch fixture recursively launched itself | The fixture observed the new-window launch through its launcher seam and exercised local project adoption independently. The Qt test passed, and the real packaged Switch Project action opened another process. |
| A background dirty child rename contaminated the active parent | The parent received an empty diagnostic list after refocus and a real `didChange`. The background edit stayed visible and unsaved. |
| Empty active buffer retained inferred scope | The Qt realtime-context test passed. The actual empty edit reached Slang and cleared the Outline, which showed the reason “the editor buffer is empty.” |

The native Slang replay also passed nested filelist Refresh, real versus false missing-module checks, and diagnostic recovery. Verible received a generated filelist and unsaved text. The AppDir passed the delivery manifest and F2 isolation gates. The ABI smoke passed 20/20 on the host and offline in CentOS 7 glibc 2.17.

Both full Qt runs passed 106 of 107 tests. The intermittent formatter settings restart test passed on the third CTest retry with the same build. All 107 cases passed across the run and retry. Both real SVN suites and the dev signal-trace tests passed in the full runs. [Repaired test output](results-5c9ba41.txt)

The scope review found all referenced product, test, build, license and documentation inputs in the PR. The staged evidence can be limited to this README and the two sanitized test summaries. Hosted Qt CI can skip standalone server-dependent tests on a clean runner. The release package step builds and compares the pinned patched server.

The first integrated run covered product commit `37798ea7ec3c65b2f951ba68426b6bea15df6c11` against dev base `ef53abfbd77126a8daa46da918891bcbf1440971`. The source diff before the build matched the committed diff byte for byte. The pinned Qt image built and linked a fresh `libvd_ffi.a`. The packaged app matched that executable by SHA-256. The build container could not resolve the linked worktree's Git metadata, so the binary's embedded crash-report revision is `unknown`.

## First run

| Surface | Result |
| --- | --- |
| Rust service and C ABI preparation | 285 tests passed. The generated header matched the committed header. |
| Slang catalog and hierarchy | 47 catalog tests and 17 hierarchy tests passed. Three catalog tests require external scale fixtures. The ordered cross-file macro and port regression passed. |
| Real LSP protocol | 19 tests passed against the pinned patched Slang server and Verible. |
| Qt suite | Configured 107 tests. The first run reached the dev tab-drag failure and the recursive project-switch fixture timeout before the container disconnected. A run of the other 105 reported 103 passed and two failed. The SVN workspace test passed separately with the required host-client discovery environment. |
| Native editor and project windows | Separate blank, Open Folder, and Switch Project windows retained the source's dirty edit. Cancellation opened no window. Closing secondary windows saved separate archives. A native tab-to-tab drag collapsed the emptied split and kept the dirty document. The Qt column drag case, file comparison cases, filelist import, and dev signal-trace cases passed. |
| Packaged project context | Verible received the generated filelist and unsaved HDL text. Slang's nested `-f` Refresh resolved `second` when enabled and restored `unknown module 'second'` when removed. Removing the Project define restored `unknown module 'child'`. A genuine `absent_module` edit reported and then cleared its diagnostic. |

## Findings on the first run

- `vedit-editor-tab-drag-tests` failed `split.pane-count` and `split.order` for the existing edge-drop path. The final-tab transfer onto another pane's tab bar passed in both the Qt and native controls.
- `vedit-rm2-project-switch-e2e` recursively launched the fixture when it activated the real Switch Project menu action and hit the 300-second timeout. Native application project switching passed.
- The active parent showed `unknown module 'child'` after an unsaved rename of the child in a different pane. The active parent's `didChange` reached the reused Slang session, which published the missing-module diagnostic. The Outline model and inline annotations consumed the error before the next clearing edit.
- `vedit-realtime-context-e2e` reported `INFERRED-SCOPE-INVALIDATION empty=0`. Its oversized, inactive-edit, and inactive-close controls passed.

The AppDir used its private runtime, patched Slang server `0.3.1+2ad996f-vedit.9ca1b597c400`, Slang CLI `12.1.0+0`, and Verible `v0.0-4298-g085eef05`. The executable embedded a byte-identical `docs/USER_GUIDE.md`. The first-run evidence is limited to public fixtures and Xvfb/xcb. [Sanitized test output](results-37798ea.txt)
