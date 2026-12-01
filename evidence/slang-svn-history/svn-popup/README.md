# SVN comparison menus

The file-history revision popup and Project History changed-file popup each offer `与 BASE 比对`, `与改动前比对`, and `与当前文件比对`. The Qt test sends the normal context-menu event to the tree viewport and uses Return or Escape inside the real popup. It checks that showing and dismissing the popup preserves the active editor widget, tab count and status. Selection then opens the actual KTextEditor comparison and verifies the left and right texts.

The temporary `file://` repository uses five distinct contents for the same path. Revision 1 contains `previous_revision`, revision 2 contains `selected_revision`, and the working-copy BASE at revision 3 contains `pristine_base`. The uncommitted disk contains `dirty_disk` and the editor contains `live_buffer`. The fixture also deletes a second file and checks that the historical row offers an unavailable BASE action. A real SVN subprocess delay checks that selecting a different changed-file row or moving to a different workspace invalidates outstanding comparisons. It also checks that a busy file history read starts only the latest queued active-file query. The Working Tree coverage exercises both File History menu entry points for openable and missing targets.

## Reproduce

Use the pinned image and SVN 1.14.5 wrappers from the [environment record](../environment/README.md). The test needs an existing Rust C ABI archive. Set these environment variables inside the `vedit-qt6-build:local` container, with the project bound at `/vedit-build` and the shared `target/qt6-build.lock` held around the container command.

```sh
svn_tools=/vedit-build/target/desktop-ux-panes-qt/gui/svn-tools
export PATH="$svn_tools:$PATH" VEDIT_SVN_BIN="$svn_tools/svn" VEDIT_SVNADMIN="$svn_tools/svnadmin" VEDIT_SVN="$svn_tools/svn"
export VEDIT_NO_ENV_AUTOCAPTURE=1 VEDIT_QUIET=1
cmake --build target/qt6-build --parallel 4 --target \
  vedit-svn-workbench-selftest vedit-workspace-vcs-selftest vedit-file-compare-selftest release_translations
ctest --test-dir target/qt6-build -R '^vedit-(svn-workbench|workspace-vcs|file-compare)-selftest$' -V --output-on-failure
```

For the native capture, mount Noto CJK fonts read-only at `/usr/local/share/fonts/qa-noto` in the container. Run the test in English and Chinese with separate capture directories.

```sh
export DISPLAY=:23 QT_QPA_PLATFORM=xcb QT_OPENGL=software LIBGL_ALWAYS_SOFTWARE=1
Xvfb "$DISPLAY" -screen 0 1600x1000x24 -ac -nolisten tcp &
display_pid=$!
trap 'kill "$display_pid"' EXIT
for _ in {1..50}; do if [[ -S /tmp/.X11-unix/X23 ]]; then break; fi; sleep .1; done
export VEDIT_SVN_UI_CAPTURE=/vedit-build/target/svn-history-popup-qa/captures-en
mkdir -p "$VEDIT_SVN_UI_CAPTURE"
timeout 45s stdbuf -oL target/qt6-build/src/app/vedit-svn-workbench-selftest
export VEDIT_SVN_ZH_CATALOGS=/vedit-build/target/qt6-build/src/app/translations
export VEDIT_SVN_UI_CAPTURE=/vedit-build/target/svn-history-popup-qa/captures-zh
mkdir -p "$VEDIT_SVN_UI_CAPTURE"
timeout 45s stdbuf -oL target/qt6-build/src/app/vedit-svn-workbench-selftest
```

## Results

- Focused CTest passed all three tests. File Compare took 16.01 s, SVN Workbench took 7.46 s, and Workspace VCS took 16.06 s. An earlier run had three Git staging assertions fail in Workspace VCS, all of which passed in the final run. [Focused log](focused-ctest.log)
- English and Simplified Chinese native runs both reported `SVN-WORKBENCH failures=0`. [English log](native-en.log) · [Chinese log](native-zh.log)
- The Chinese screenshots show the three visible choices and the selected revision compared with pristine BASE. [File History popup](file-history-menu-zh.png) · [Project History popup](project-history-menu-zh.png) · [Project BASE comparison](svn.ui.project-popup-compares-base.png)

The fixture uses a local repository, Qt context-menu and keyboard events, and one native theme. Independent verification can run the exact same candidate from `target/svn-history-popup-qa/frozen/`.

| Artifact | SHA-256 |
| --- | --- |
| `vedit-svn-workbench-selftest` | `82340557e0100391cc49e77e4c944c64eb9a196ab5ce7afe9292d877b56fd0b0` |
| `zh/vedit_zh_CN.qm` | `b43442cf304aadd1ef8f32fdf53558093653d50953298386f33eede9718d2a59` |