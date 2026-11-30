# SVN file and Project History

Base `2a620f5dd97c5ea5d5430a45469034d0e4be0caf`, with the SVN worktree changes under test. Qt 6.10.2 and KF6 6.24.0 run in `vedit-qt6-build:local`. The staged `svn` and `svnadmin` wrappers run Subversion 1.14.5. The test creates a temporary `file://` repository, makes real SVN commits and removes the fixture on exit. It never reaches a remote service.

## Reproduce

The shared build setup is in the [environment record](../environment/README.md). Run the archive build before the focused commands when Rust sources changed.

```sh
VEDIT_SKIP_IMAGE_BUILD=1 flock target/qt6-build.lock bash scripts/build-qt.sh --no-test
mkdir -p target/slang-svn-history-qa/t3-build/captures
flock target/qt6-build.lock docker run --rm --network none \
  --mount "type=bind,source=$PWD,destination=/vedit-build" \
  -w /vedit-build vedit-qt6-build:local bash -ec '
    export HOME=/tmp/vedit-svn-qa VEDIT_NO_ENV_AUTOCAPTURE=1 VEDIT_QUIET=1
    mkdir -m 700 "$HOME"
    svn_tools=/vedit-build/target/desktop-ux-panes-qt/gui/svn-tools
    export PATH="$svn_tools:$PATH" VEDIT_SVN_BIN="$svn_tools/svn" VEDIT_SVNADMIN="$svn_tools/svnadmin" VEDIT_SVN="$svn_tools/svn"
    svn --version --quiet
    svnadmin --version --quiet
    cmake --build target/qt6-build --parallel 4 --target \
      vedit-svn-workbench-selftest vedit-workspace-vcs-selftest vedit-file-compare-selftest release_translations
    ctest --test-dir target/qt6-build -R "^vedit-(svn-workbench|workspace-vcs|file-compare)-selftest$" -V --output-on-failure
  '
```

For native screenshots, mount the host Noto CJK font directory read-only into `/usr/local/share/fonts/qa-noto` and use a fresh `VEDIT_SVN_UI_CAPTURE` directory for each locale. Use the same SVN and Qt environment as above. The Xvfb wrapper stalled before launching the test on two invocations, so the final captures start the display directly in the isolated container.

```sh
export DISPLAY=:23 QT_QPA_PLATFORM=xcb QT_OPENGL=software LIBGL_ALWAYS_SOFTWARE=1
Xvfb "$DISPLAY" -screen 0 1600x1000x24 -ac -nolisten tcp &
display_pid=$!
trap 'kill "$display_pid"' EXIT
for _ in {1..50}; do if [[ -S /tmp/.X11-unix/X23 ]]; then break; fi; sleep .1; done
export VEDIT_SVN_UI_CAPTURE=/vedit-build/target/slang-svn-history-qa/t3-build/captures-en
mkdir -p "$VEDIT_SVN_UI_CAPTURE"
svn_workbench_test=target/qt6-build/src/app/vedit-svn-workbench-selftest
stdbuf -oL "$svn_workbench_test"
export VEDIT_SVN_ZH_CATALOGS=/vedit-build/target/qt6-build/src/app/translations
export VEDIT_SVN_UI_CAPTURE=/vedit-build/target/slang-svn-history-qa/t3-build/captures-zh
mkdir -p "$VEDIT_SVN_UI_CAPTURE"
stdbuf -oL "$svn_workbench_test"
```

## Results

| Run | Result |
| --- | --- |
| Focused CTest, offscreen Qt | `100% tests passed, 0 tests failed out of 3`. File Compare 16.15 s, SVN Workbench 6.70 s, Workspace VCS 16.15 s. [Log](focused-ctest.log) |
| Native English, Xvfb/xcb | `SVN-WORKBENCH failures=0`. [Log](native-en.log) · [File History](file-history-en.png) · [Project comparison](project-compare-dirty-disk.png) |
| Native zh_CN, Xvfb/xcb with Noto CJK | `SVN-WORKBENCH failures=0`. The comparison action used `与当前比较`, and its selected revision and working buffer had the expected text. [Log](native-zh.log) · [File History](file-history-zh.png) · [Project menu](project-history-menu-zh.png) |

The regression opens the real History and Project History widgets. A test proxy pauses one real SVN `log` or `cat` call so the test can switch editor, revision, tab or workspace before the old read returns. The native comparisons assert both KTextEditor documents, including an empty buffer, a nonactive unsaved buffer, clean and dirty disk contents, a missing file, and a missing checkout. A save regression checks that externally changed binary bytes remain intact even when the live editor supplies the comparison text. The history surface displays up to the existing 200-revision bound and shows a notice at that limit. The fixture uses local repositories and covers one native theme. Independent review runs separately.

Focused build SHA-256 values from this run:

- `vedit-svn-workbench-selftest` `07ccf0cdd6a9cdcb23bcb65f9d04d071db2fc06da8ad76fd4dfc95cdb51ebf18`
- `vedit_zh_CN.qm` `9d059279768bbdcd7354300e9e927768023dedfd7a3e0684ca29222355c325f5`
