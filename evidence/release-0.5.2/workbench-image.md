# VEdit 0.5.2 README workbench screenshot

**PASS.** The [README workbench figure](../../docs/images/vedit-workbench.png) and its Simplified Chinese alt text accurately describe the native 0.5.2 workbench. Both independent read-only visual QA passes agreed. The current [user guide](../../docs/USER_GUIDE.md) contains no inline screenshots. This completes the screenshot check in the [release runbook](../../docs/RELEASING.md#发布-pr-前核对并修正文档).

## Candidate and captures

Captured at `2026-12-01T01:25Z` from the frozen candidate `a14ed522d8ee4d6be893820bbb54c70d35ddc430` (tree `f8e9ad6cd93f6e49b1ee53d1a57980824b7eb8fb`). The baseline tag was `v0.5.1`. The capture binary `vedit-app-t6` and the binary queried with `--version` had the same SHA-256. `--version` returned `vedit-app 0.5.2` with exit 0. The actual Help menu opened About VEdit, which displayed `版本 0.5.2`. Escape dismissed the About window and left the workbench open.

| Input | Observed value |
| --- | --- |
| Local candidate binary | `target/release-qa/t4-GLkubF/source/target/qt6-build/src/app/vedit-app-t6` |
| Binary SHA-256 | `3df5fbcbb018bedf7d0f40779c30cce29ec13bf9aae82bc79c451dc2fb91ab6b` |
| Simplified Chinese catalogue SHA-256 | `b43442cf304aadd1ef8f32fdf53558093653d50953298386f33eede9718d2a59` |
| Pinned Qt image ID | `sha256:21b17947963ee00e16e71fcdd20b4bbb051ab9ad28b988035b12262d8263790b` |
| Qt, KTextEditor and capture environment | Qt 6.10.2, KTextEditor 6.24.0, Xvfb `2:21.1.22-1ubuntu1.3`, xcb, software rendering, 1440×900 at 96 dpi. Fontconfig selected Noto Sans CJK SC and Noto Sans Mono CJK SC from `fonts-noto-cjk` `1:20240730+repack1-1build1`. |
| Public fixture | [`tests/fixtures/signal_trace`](../../tests/fixtures/signal_trace/sources.f), mounted read-only at `/signal_trace` from the frozen snapshot. |

The native PNGs, raw runtime log, X11 window inventories and image diff JSON are in ignored `target/release-qa/t6-workbench-052/`. The PNGs are RGB and decoded successfully.

| Image | Dimensions | Bytes | SHA-256 |
| --- | ---: | ---: | --- |
| README `docs/images/vedit-workbench.png` | 1440×900 | 208,080 | `dc8f44d42769df2e720ee293f046b441817a48a48a0ec2561a300424abcb3f4a` |
| Candidate `workbench.png` | 1440×900 | 216,057 | `9f306d93300f759329c0071b3d6a59d98fb2ee86c9193b7ba7cdd04c5ce79c0d` |
| Candidate `help-menu.png` | 1440×900 | 218,090 | `264c424820a3cb32cc71575224b6a1ba9258cf523c148605cb432b35444f4d2b` |
| Candidate `about.png` | 412×287 | 37,116 | `f252460a064aec7d61be6c5bfa41aaf0f6a9cc087ba35fe74bc6651491639281` |

## Observations and independent review

| Area | Result |
| --- | --- |
| Menu bar and tool controls | Both show File, Edit, View, Project and Help in Simplified Chinese and the same order. The depicted arrangement has dock control rows and no separate global toolbar row. |
| Center and left docks | Syntax-highlighted `top.sv` is active, `leaf.sv` is open and inactive, and the cursor is at `6:20` with 122% zoom. Project shows one imported `sources.f` and three files. The Files dock shows the expanded `signal_trace` fixture with `leaf.sv` selected. |
| Right docks | The module tree shows `cap` and expanded `top` with two `leaf` instances and one `io` instance. The Interface lists the same three one-bit logic inputs `clk`, `a` and `b`. The Outline shows the same opening symbol rows and visible unused-net warnings for `out1` and `out2`. The heading reports three diagnostics and the visible warning summary reports two, as in the reference. |
| Typography and session variation | Chinese text is legible. Both views have a partly visible lower Outline row, ellipsized warning text and a scrollable Files list. The built-in `visual-qa` comparison found 53,220 of 1,296,000 pixels different (4.11%, similarity 96/100). Small dock boundary shifts, catalog timing, peak memory and the Outline clock account for the visible differences. |
| Help and About | Screen capture verified Help → User Manual (F1) and Help → About VEdit. The About dialog displayed `版本 0.5.2`. `about-windows.txt` recorded workbench XID `0x400007` and About XID `0x400024`. `after-about-windows.txt` recorded only the original workbench following Escape. |

Architect Pass A verified the evidence for native project import, tabs, project model and Help/About interaction. Vision Analyst Pass B independently opened the reference and both candidate views and verified the layout and CJK text. Both reported PASS for keeping the existing README screenshot and alt text. The comparison covered the single workbench arrangement documented in the README, and About as a release version check. Motion timing, focus traversal and the accessibility tree were outside this check.

## Reproduction

Follow the [0.5.1 capture recipe](../release-0.5.1/workbench-image.md#reproduction). Mount the candidate snapshot and public fixture read-only, the Noto CJK font directory read-only, and an isolated profile writable. Run the pinned Qt image with `--network none`. The existing `x11ctl`, `x11drag` and `x11windows` helpers from `target/readme-native-051/` were mounted read-only at `/prior`. For these capture helpers only, `LD_LIBRARY_PATH=/capture-lib` supplied the host `libXtst.so.6`. The product used the pinned Qt image's libraries.

```sh
Xvfb :99 -screen 0 1440x900x24 -dpi 96 -nolisten tcp
# In the container, in a separate shell on the same display
export DISPLAY=:99 QT_QPA_PLATFORM=xcb QT_OPENGL=software LIBGL_ALWAYS_SOFTWARE=1
export HOME=/capture/final-profile XDG_RUNTIME_DIR=/capture/final-profile LANG=C.UTF-8
export VEDIT_NO_ENV_AUTOCAPTURE=1
export VEDIT_SLANG=/vedit-build/build/slang/out/slang
export VEDIT_SLANG_SERVER=/vedit-build/packaging/runtime/out/slang-server-cache/extract/slang-server
cd /signal_trace
app=/vedit-build/target/qt6-build/src/app/vedit-app-t6
"$app" --version
"$app" --state-dir /capture/final-profile /signal_trace /signal_trace/top.sv
```

The isolated profile had mode 0700 and contained `"ui.language" = "zh_CN"`. To reproduce the prior screenshot's tool availability, the capture supplied `VEDIT_VHDL_LS` and `VEDIT_GHDL` from the candidate VHDL payload and `VEDIT_VSG` via a scratch launcher calling the payload's verified `vsg.__main__.main` entry point. The actual run found all three tools. The final session transitioned to live Slang and three project files after filelist import. It reported `unused-but-set-net` on `top.sv` line 2 columns 31 and 37.

Use `x11windows` to identify the client, then `x11ctl frame "$xid" 1440 900`. The XTest sequence was to close Project LINT at `(1414,681)`, click filelist import `(128,120)`, double-click `sources.f` in the chooser `(552,282)`, double-click `leaf.sv` in the Files dock `(110,828)`, select `top.sv` `(360,44)`, and move the dock splitters with `x11drag 1046 244 923 244`, `x11drag 1200 400 1200 338` and `x11drag 1200 544 1200 557`. Select `top` in the module tree `(966,153)`, focus the editor `(540,190)`, send `x11ctl key Control_L equal` twice, click line 6 `(548,187)`, and move the pointer away. Capture the composited client through `x11ctl capture "$xid"`, which writes PPM from XGetImage. Encode that stream directly with `ffmpeg -hide_banner -loglevel error -f image2pipe -i - -frames:v 1 -pix_fmt rgb24 -threads 1 workbench.png`. The Help coordinates were `(322,13)`, then `(349,73)` for About. Read its client XID with `x11windows` and capture it the same way. The workbench was `0x400007`, 1440×900 at `+0+0`.

## Applicability to the complete 0.5.2 candidate

The independent reviewer reopened the README image, the native capture, and the native About dialog. The menu order, active `top.sv` and open `leaf.sv` tabs, imported `sources.f`, expanded module tree, `clk`/`a`/`b` ports, and Outline warnings all agree with the README image and its current version-neutral alt text. About displays `版本 0.5.2`.

The runtime UI sources, resources, translations, public fixture and README PNG are identical between the capture commit `a14ed522d8ee4d6be893820bbb54c70d35ddc430` and the complete candidate `5e709ff9cee540b3a2d0a6c190b048d88910ca13`. The rebuilt candidate has a different SHA-256 because it embeds the revised guide and includes its build revision. Its CLI reports `vedit-app 0.5.2`. The revised guide adds standalone Slang and SVN history guidance and updates the installation examples. Those passages are outside the pictured workbench and About surfaces. The independent review accepts the existing PNG and the pinned native capture for the complete candidate. [Final binary identity and version](local-qa/final-version-ffi.log)

## Prior publication checks

The [0.5.1 publication evidence](../release-0.5.1/publication.md) documents a successful real-byte check. Local `.mpd/verify-v051-public.py` is the version-specific template. It streams the three anonymous public downloads and compares byte counts and hashes against the public `SHA256SUMS`, GitHub API metadata and the exact tag attempt's `package/81-release-assets.tsv`. It also checks public documentation blob IDs and the workbench PNG. Its tag, expected names, receipt path and README conditions need updating for 0.5.2.

Local `.mpd/sync-v051-evidence.py --check-home v0.5.2` is the generic read-only rendered homepage check once the 0.5.2 tag exists locally and the release is public. It checks the latest stable redirect and the actual rendered guide, note and PNG links, then verifies the PNG and related blobs against the tag. This task located the helpers for the eventual release verification.
