# Qt6 workbench verification

## Baseline

The baseline is `6a729a5b096b5494f2683db19ecb0a33cd35cc78`, copied with `git archive` to the ignored `target/reviewer-baseline` directory. A pinned Qt6/KF6 build and Rust service build completed there. The source snapshot remained clean after adding Git metadata for that exact commit. The Git metadata allowed the ABI smoke to detect the repository containing its fixture. The first run without it passed the project ABI checks and failed the separate VCS check. The repeated run passed all 13 focused CTests. [Build log](baseline/build.log) · [First CTest run](baseline/import-ctest.log) · [13 passing CTests](baseline/import-ctest-git.log)

| Input | Baseline identity |
| --- | --- |
| Ubuntu Qt build image | `sha256:21b17947963ee00e16e71fcdd20b4bbb051ab9ad28b988035b12262d8263790b` |
| Qt and KDE libraries | Qt 6.10.2, KF6 6.24.0, KTextEditor and KSyntaxHighlighting 6.24.0, tree-sitter 0.25.9 |
| Rust build image | `sha256:0798e93a6d3026424dfcda486014462298474a3e773e448e31856028f921a0e0`, Rust 1.99.0 |
| Slang CLI | 12.1.0+0, SHA-256 `63cb60a05f6ca57f648b8e2ef6de61ee0a3132c1c9d481f831dba52388832252` |
| Slang server and Verible | Slang server 0.3.1+, Verible `v0.0-4298-g085eef05`, both matched the release evidence hashes |
| Fresh baseline application | SHA-256 `b3ba8b8449db00e5ea2207cac7319f85fb12cbedf4573162a866f5e28077e0b9` |

[Tool checks](baseline/tools.log) · [Prior Qt image verification](../release-0.5.2/local-qa/README.md)

## Import and module dependency contract

- `ProjectModel` owns the explicit filelist, parsed compiler inputs and the configured top. Folder-only mode starts no catalog. The module tree runs Slang against the imported set and publishes the resolved definitions, ownership and direct dependency sites. Setting the top reruns the catalog and changes reachability.
- The module catalog keeps definitions keyed by name and records individual source sites under each definition. `vedit.moduleTree.owners` maps included definitions to their compilation units. `closure`, `closureSites` and `includedDefinitions` inform realtime analysis and navigation. `shadowedFiles` records definitions the consumer should exclude from compilation. The focused CTests exercise filelist expansion, top and fallback behavior, source authority, duplicate-definition handling, realtime and Slang/Verible navigation. [Module-tree integration](../../src/workspace/module_tree/module_tree_integration.cpp) · [Diagnostics integration](../../src/workspace/diagnostics/diagnostics_integration.cpp) · [Focused CTest log](baseline/import-ctest-git.log)
- The probe imports four explicit `.sv` files with an include directory. It keeps a fifth `.sv` file unlisted as a control. `qa_top` contains `left_instance` and `right_instance`, both of type `branch`, with a nested `leaf_instance`. The `branch` definition lives in `inc/branch_impl.svh` and is owned by `rtl/branch.sv`. The baseline records the two sites at distinct positions and shows a grouped `branch | 2` row. The published top closure and realtime/session files contain the direct child compilation unit, while `leaf.sv` enters the branch's closure. Import performs one catalog pass and zero project lint passes. Setting `qa_top` triggers a second pass and excludes auxiliary `aux` from reachability. [Fixture](import-fixture/sources.f) · [Baseline probe output](baseline/import-probe-stable.log)

## Review controls

- The frozen baseline passed all eight comparison, split, and settings control CTests. The early candidate comparison crashed on closing an editor view. A symbolized trace showed a comparison event filter requesting pixel geometry while KTextEditor destroyed the view. The repaired native comparison checks exercise closure and report no faults. [Baseline control](baseline/ui-control.log) · [Crash trace excerpt](pre-repair/compare-crash.log)
- Before the elaboration repair, both parameterized siblings showed both leaf types and only the zero-indexed generated instance appeared. The rendered row count still matched the expected count. The independent fixture now checks complete clipboard paths and module names, including array indices. [Failing control](pre-repair/elaboration.log) · [Elaboration fixture](elaboration-fixture/sources.f)
- Before the empty-line highlight repair, the cursor reached the right row in an empty document and on a trailing empty line, with zero added yellow pixels in either row. The repaired probe uses the same files, jump request and pixel count. The search selftest separately checks view-local rendering and dismissal on cursor movement. [Failing control](pre-repair/jump.log) · [Probe source](cross_entry_probe.cpp)
- The intermediate `634b3508c77aa81667f63d14331e1993937d12b2` suite passed all 105 CTests and the narrow dock repair checks. Later changes to the hierarchy and jump marker required a fresh build and test run. [Intermediate suite summary](pre-repair/ctest-summary.log) · [Project tab checks](pre-repair/project-tabs.log)
- The duplicate-definition control showed `shadowed_leaf wrong_child` under a conflict whose definition action opened the winning source file. The pinned native probe exercises the same actual import and context actions after the repair. Its expectations cover the conflict site, the winning definition and a valid sibling’s path and jump. [Failing duplicate control](pre-repair/duplicate.log) · [Duplicate fixture](duplicate-fixture/sources.f)

## Committed candidate

**Independent acceptance passed for `adc5d8b3622f75012787005599a23a5d6cfb68e4`.** The pinned CMake build and all 105 registered CTests completed with exit 0, and CTest reported no skips. The supplemental Rust deep-lint suite passed 239 tests with four marked ignored. The build regenerated the Rust library and C header and embedded the checked commit in the Qt build. The header comparison found zero changes across 86 existing native struct declarations and catalog prototypes. The elaborated-tree result and its deallocator are additive. [Full Qt results](candidate/ctest.log) · [Focused excerpts](candidate/ctest-acceptance.log) · [Build metadata](candidate/build.log) · [Embedded commit](candidate/cmake-head.txt) · [Application hash](candidate/product-sha256.txt) · [Rust checks](candidate/rust.log) · [Deep-lint tests](candidate/deeplint.log) · [ABI comparison](candidate/catalog-abi.log)

| Criterion | Observed evidence |
| --- | --- |
| 1. Code fonts | The Preferences dialog applied and retained font family and size. Tests exercised live preview, cancel, commit and reopen, both comparison sides and newly opened views. Both column-layout variants used the shipped Noto CJK font and checked fixed-pitch geometry. [Native Preferences checks](candidate/native.log) |
| 2. Module instances | Both parameterized siblings showed only their selected child. The clipboard returned all ten exact paths, including generated `[-1]`, `[0]`, `[1]` and declared array `[1]`–`[3]`. For conflicting declarations, the tree kept the exact parent site, opened the adopted definition, hid the shadowed descendants and preserved navigation on the valid sibling. [Instance paths](candidate/elaboration.log) · [Duplicate module proof](candidate/duplicate.log) · [Native module actions](candidate/native.log) |
| 3. File operations and comparison | Native tree-to-tab and tab-to-tree runs resolved both modified KTextEditor documents in the comparison, preserved exact unsaved text and left disk bytes unchanged. The clipboard carried project-relative text. The file-tree regression covers URL copying, folder selection and byte-preserving collision handling. [Cross-entry checks](candidate/cross-and-jump.log) |
| 4. Comparison alignment | Native comparison checks covered aligned common rows, hatch-marked padding, the distinction from real blank rows, zoom, scroll, copy, applying and undoing edits, and SVN read-only sides. [Native comparison checks](candidate/native.log) |
| 5. Project tabs | All five existing views switched at a 272 px tab-bar width. The native arrow exposed the overflow without eliding the labels. The dock-sizing and project selftests cover retained geometry and selection. [Tab and tree records](candidate/project-tabs-and-tree.log) · [Native dock check](candidate/native.log) |
| 6. Jump highlights | The native module and search checks cover source cursor positions, exact UTF-16 target ranges and line fallback. The independent xcb probe painted 672 additional yellow pixels on each empty target row, preserving focus and original text. [Native checks](candidate/native.log) · [Empty rows](candidate/cross-and-jump.log) |
| 7. Tab actions and four splits | The native editor-area test exercised the clicked tab in Up, Down, Left and Right and verified geometry, document identity, active focus and focus restoration. Cross-entry tests cover the same tab menu’s path and comparison actions. [Native editor checks](candidate/native.log) · [Tab comparison](candidate/cross-and-jump.log) |
| 8. Pane closure | Native editor-area tests exercised final-tab collapse, dirty cancellation and independent/shared buffers. The application’s registered offscreen selfcheck checked removal of the dedicated pane button and retention of the final untitled view. [Native and application checks](candidate/native.log) |
| Import compatibility | Exact match across 48 normalized observations on the same filelist and probe. Included-definition ownership, direct dependency sites, model files, diagnostic input sets and explicit-top semantics matched. The baseline grouped the branch instances and the candidate shows each sibling with its own leaf. [Baseline observations](baseline/import-observations.txt) · [Candidate observations](candidate/import-observations.txt) · [Comparison result](candidate/import-compare.log) |

Screenshots and verbose logs are local build evidence under `target/reviewer-raw/final-adc5`. The recorded hashes identify the rendered artifacts. The xcb probes use Xvfb and Qt events. The production application smoke uses its registered offscreen platform. The search selftest skips two permission-denial checks when the container runs as root. The module closure selftest delegates generated build-context file contents to its pinned Rust ABI test. [Capture manifest](candidate/native-captures.sha256) · [Probe and fixture hashes](candidate/probe-inputs.sha256) · [Focused excerpts](candidate/ctest-acceptance.log)

The verifier bound the review loop and probed its artifacts. The frozen gate table did not provide a gate scoped to this nested checkout, so the independent verdict is recorded here with direct evidence.

## Reproduction

Build from the snapshot or candidate using the staged, hash-checked Slang CLI and the pinned Qt image.

```sh
VEDIT_CI_LOG_DIR=target/reviewer-logs \
VEDIT_SKIP_IMAGE_BUILD=1 \
VEDIT_QT6_BUILD_IMAGE_REF=sha256:21b17947963ee00e16e71fcdd20b4bbb051ab9ad28b988035b12262d8263790b \
bash scripts/build-qt.sh --no-test
```

Run `run_qt_regressions.sh import` in the same Qt image with the built source tree at `/vedit-build` and the staged SVN root at `/review-tools`. Run `run_import_probe.sh` with this evidence directory mounted read-only at `/review-evidence`. The probe links the existing production libraries using the module closure test's compiler and linker options. It runs on a private Xvfb server with Qt's xcb platform. Compare the normalized `OBS` lines between builds. The `TREE` lines record visible changes separately. [Regression runner](run_qt_regressions.sh) · [Probe runner](run_import_probe.sh) · [Probe source](import_probe.cpp)
