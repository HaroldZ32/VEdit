# Slang editing and SVN history comparisons

The final product code is `1c71acf341abd670b784c90c250a28cf5a668d26`. The tests used the pinned Qt build, the packaged slang-server 0.3.1+ and a local SVN 1.14.5 repository. The subdirectories include intermediate candidates, so use the final results below for acceptance.

| Scenario | Result |
| --- | --- |
| Standalone HDL editing | With 7,417 unrelated HDL files, initialization took 2.90 ms and outline took 0.65 ms. Unsaved and saved newly typed references navigated to the expected file after the editor sent `didChange`. [Final measurements and screenshots](qa/final-language/README.md) |
| Filelist project | With 65 linked files, 62 containing 10,500 declarations each, one editor document opened. The build took 13.30 s, outline took another 39.23 ms, and the app exited normally. [Runtime evidence](qa/final-language/product-heavy.log) · [Reproduce the load](reproduce/README.md) |
| Language regression | 230 Rust tests, strict Clippy, 11 focused Qt CTests and 11 real-server context checks passed. The original single-file fixture reproduced the recursive crawl and stayed below 10 s on this host. The old queued project probe exceeded 15 s. [Regression runs](loose/README.md) · [Baseline](baseline/README.md) |
| SVN history | Both menus show the three comparison choices. The local fixture distinguished the selected revision, its predecessor, the file’s own BASE in a mixed-revision checkout, dirty disk and the matching live buffer. Opening a menu and cancelling preserved the editor. [Independent English and Chinese checks](qa/menu/README.md) · [Final build smoke](qa/final-language/svn-smoke.log) |
