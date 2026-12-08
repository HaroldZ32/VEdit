# Project window launch and recovery

The delivered `4a451ab` AppImage restored a previously opened `.f` text tab through the interactive file-open path. The import prompt appeared before the workbench mapped. Restoring the same tab now opens it as text, and an explicit open still offers Import when appropriate. The launch path shared by the four File actions now skips an unavailable inherited `APPIMAGE`, uses the existing packaged environment cleanup, and reports a launch that ends before a window paints. [Baseline restoration](baseline-restore.log) · [Fixed restoration](fixed-restore.log) · [Baseline launch diagnostics](baseline-launch-diagnostics.log)

## Native results

| Action | Direct executable | Scratch AppImage |
| --- | --- | --- |
| New Window | Separate visible blank window | Separate visible blank window |
| Open Folder | Separate visible window for `nested/opened` | Separate visible window for `nested/opened` |
| Switch Project | Separate visible window for `nested/switched` | Separate visible window for `nested/switched` |
| Recent Folders | Reopened `nested/switched` in a separate visible window | Reopened `nested/switched` in a separate visible window |

The parent stayed viewable with its original project throughout. X11 map-state and PID checks verified the child windows, and the child argument identified the requested nested root. All four actions also worked from a healthy parent on the delivered baseline. [Baseline direct](baseline-direct-actions.log) · [Baseline package](baseline-packaged-actions.log) · [Fixed direct](fixed-direct-actions.log) · [Fixed package](fixed-packaged-actions.log)

- With a missing `APPIMAGE` and an otherwise usable extracted AppDir, the baseline raised an `execve` error and no child mapped. With the same missing value, the fixed persistent AppRun opened a child window. [Baseline stale image](baseline-stale.log) · [Fixed stale image](fixed-stale.log)
- To exercise post-detach failure, a persistent AppRun parent inherited the executable AppImage path without an extraction flag. The child could not mount the image on the FUSE-less host. On the baseline, the runtime printed a FUSE error and the visible parent gave no failure message. The fixed parent stayed operational and displayed a startup failure in the status bar. [Baseline runtime output](baseline-launch-diagnostics.log) · [Fixed child exit](fixed-child-exit.log) · [Status bar screenshot](child-launch-error.png)
- The red CTest run failed on the restored filelist prompt and stale launcher selection. The final build passed `vedit-filelist-open-e2e`, `vedit-app-i18n-selftest`, and `vedit-editor-area-selftest`, followed by the application selfcheck. The package’s extracted executable matches this build. The remainder of its AppDir matches the verified input package. [Red CTest](red-ctest.log) · [Final build and tests](final-build.log) · [Final package identity](final-repack.log)

## Build and test scope

The repair build used the pinned `vedit-qt6-build:vepk-candidate-20261205` container in `target/t28-window-recovery`. It copied the existing Rust archive into that build directory. The LINT lane used `target/t29-realtime-diff`. Each GUI run used synthetic HDL, a separate HOME and XDG profile, a private D-Bus session, and Xvfb. The direct binary used the existing runtime’s `libtree-sitter.so.0.25` in an isolated single-library search directory. The packaged success case used extraction mode. A positive FUSE mount and the reporter’s desktop and settings were unavailable.

The temporary AppImage and native executable live under `target/t28-window-recovery`. For an extraction-mode GUI replay, set `APPIMAGE_EXTRACT_AND_RUN=1` and run `xvfb-run -a -s '-screen 0 1440x900x24' dbus-run-session -- bash evidence/window-recovery/window-probe.sh matrix NEW_SCRATCH_DIR APPIMAGE_PATH` from the worktree. Use `restore` in place of `matrix` for the archived `.f` replay. The screenshot and logs are retained here. [GUI driver](window-probe.sh)

The patch changes `src/app/app_shell.cpp`, `src/app/editor_area.cpp`, `src/app/i18n.cpp`, `src/app/i18n.h`, and `src/app/main.cpp`. The regression tests are in `src/app/i18n_selftest.cpp` and `src/workspace/project/filelist_open_e2e.cpp`.
