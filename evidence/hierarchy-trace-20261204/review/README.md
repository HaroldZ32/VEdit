# Native verification for hierarchical lint and signal trace

## Integrated candidate summary

The final integrated app was built from task worktree base `d5b7d246d9384297b6cb73a912762558e8377c5f` plus the implementation now recorded in commit `5133739d6d77aadc72b3f5cf26a7708cdf2fe4a6`. Its SHA-256 was `8cb2dd06e9925a2a0b8b09373c7bb5b302785d936e62a16c6940f09568a2bbbf`, with Rust archive `ef18152a10aa555754fe2d39343491d29d5a0e2a0738f981c9e0470e0e2af3a8`. The final build and all 30 selected Qt CTests passed. [Final source scope](t16-final-source-scope.log) · [Final native matrix](t16-final-native.log)

| Area | Exact candidate observation |
| --- | --- |
| Imported lint scope | 3 primary files from 4,198 imported sources, 4 after an unsaved newly referenced child. The genuine unknown remained and no settled boundary errors appeared. Thirty cold Outline samples reported waiting instead of false diagnostics. The correct context and wire response arrived 4.02 s after import. The unsaved child produced its fourth operand and matching wire diagnostic 880 ms after the final key. [Scope](t16-scope.log) · [Cold Outline](t16-cold-outline.log) |
| Interactive lint | Six edits in the 4,194-file design showed an error in 1.15–1.20 s (median 1.19 s), and correction cleared it in 0.36–0.40 s (median 0.39 s). The rapid burst's last key produced a visible error after 1.22 s. Project-menu response was 0–30 ms across three samples. There were no steady-state build registrations or restarts. [Cadence](t16-cadence.log) |
| Ordered macros and full manual lint | The 171-file Qt fixture used 142 immediate primary operands, tested different active and child macro values through an observed 4-bit to 8-bit diagnostic, exercised a macro-selected header and a macro-sensitive lazy descendant, and checked dirty child selection and context reuse. The deeper open file used one primary. Manual lint covered all 171. The measured results cover these macro and include cases. Highly dynamic source arrangements and proprietary projects are outside this evidence. [Native matrix](t16-final-native.log) |
| Saved connectivity | Repeat local queries across 20,000 elaborated leaf instances displayed in 50–60 ms with explicit omission. Saved edits, changed nested filelist with failed refresh, one successful replacement, cache corruption, a first partial graph and folder-only controls passed on the final app. [Fanout](t16-fanout.log) · [Failed and successful refresh](t16-changed.log) · [Partial result](t16-partial.log) |
| Native quality gates | All 30 selected CTests, the direct 11-check real Slang context test and the xcb window smoke passed. The pinned Rust suites of the four affected crates passed 630 tests, with four pre-existing ignored cases. Pinned Cargo format and warning-denied Clippy passed. [Native matrix](t16-final-native.log) · [Affected Rust tests](affected-rust-tests.log) · [Rust format and Clippy](exact-rust-quality.log) |

The first integrated CTest pass had 18 green cases and one held-AST trace fixture failure. Its isolated reproduction showed that Preferences restored the real compiler and bypassed the fixture's wrapper. The corrected fixture selected the wrapper through regular settings. Three independent reruns on the exact candidate all reached the hold, preserved the previous cache during the race, and published a replacement on retry. Initial expanded testing passed 10 of 11 related Qt cases. Four assertions in the remaining workspace diagnostics selftest diverged from the frozen release. The final repair kept the saved CLI pass restricted to clean fallback targets and restored Ready for a valid live diagnostic session even when all saved fallback targets were dirty. The repaired CTest passed with the dirty-analysis freshness assertions intact. [Initial integrated suite](exact-native-initial.log) · [Held trace rerun](exact-trace-initial-rerun.log) · [Corrected trace reruns](exact-trace-corrected-repeat.log) · [Expanded suite and release comparator](exact-broader-qt.log) · [Final native matrix](t16-final-native.log)

All review fixtures are generated SystemVerilog or the repository's existing synthetic test inputs. Captured output contains container-local and disposable test paths, tool and artifact identities, and selected assertions. X11 captures and full raw compiler streams stayed in ignored scratch. Seven synthetic lint-prototype LSP excerpts originally contained the local checkout path in fixture URIs. That prefix was normalized to `/vedit-build`; the diagnostic text and results were retained. A batch-wide text scan found no remaining private host paths or common credential patterns.

## Release baseline

The task worktree started at `d5b7d246d9384297b6cb73a912762558e8377c5f`. Its difference from `v0.6.2` is one publication evidence file. The frozen release source `4d90991650a14e9ae51db15b77cb4f53da3bb6cc` and the annotated tag’s commit `53e03bf4a3fb666e8846801823e679e7c27bd698` have the same Git tree `378f4105f5964cffc209987d211bf3c17ea0008a`. The locally built warm binary from that frozen source was copied into the task worktree at `target/hierarchy-trace-review/baseline/vedit-app`. Its SHA-256 is `9c8d8df8e55e5af0812698c6f28b4b59ad403faa379416b754ec04cfd6b974fc`. Release publication verification has its own evidence. [Publication record](../../release-0.6.2/publication/README.md)

| Baseline case | Observed result |
| --- | --- |
| Native app identity and Rust C ABI smoke | `vedit-app 0.6.2` and `FFI-ABI-SELFTEST ok=1 checks=20 failures=0` |
| Xvfb/xcb software rendering | `vedit-m0-smoke --selfcheck` exited 0 |
| Real slang-server compiler context | 11 checks, 0 failures, 0 skips |
| Realtime depth-switch regression | 62 checks, 0 failures, 1 documented skip for the catalog closure owner |
| Signal trace selftest variants | Default, oversize, deep, many files, and uncached all exited 0 |

All baseline subprocesses ran in a network-disabled pinned Qt6 container with a read-only task worktree mount and disposable HOME/XDG data. The log records the commands, executable hashes, wall times, and assertions. The per-process timing includes Qt startup and test assertions. It cannot be interpreted as trace import or query latency. [Baseline log](baseline.log)

## Build and test coordination

| Input | Identity |
| --- | --- |
| Qt image `vedit-qt6-build:local` | `sha256:675ee2a62f2518aae8a61905e4c28c40dc1f780e75afb007082dca4bc6f9daf5`, Qt 6.10.2, KF6 6.24.0 and tree-sitter 0.25.9 |
| Rust image `vedit-build:local` | `sha256:0798e93a6d3026424dfcda486014462298474a3e773e448e31856028f921a0e0`, Cargo and Rust 1.99.0 |
| Slang CLI at `build/slang/out/slang` | `63cb60a05f6ca57f648b8e2ef6de61ee0a3132c1c9d481f831dba52388832252` |
| Released patched slang-server at `target/hierarchy-trace-review/release-slang-server` | `731727399ba3e83c8c33d7d3f0043b5555e847822422efa866173f2a77399a35`, `0.3.1+2ad996f-vedit.9ca1b597c400`, extracted executable from the frozen release staging AppDir |
| Upstream slang-server control at `packaging/runtime/out/AppDir/bin/slang-server` | `134f4d0b495bb271bf701b109346ee0b28a348da4388cc408e0b85c191b66459`, `0.3.1+` |
| Verible language server at `target/hierarchy-trace-tools/bin/verible-verilog-ls` | `07bf6b456dae27815cc1d6f9952beb232a5d4b3242c5e11a417028b64e67b845` |

Run from `work-hierarchical-lint-trace/`. The repo build wrapper places the Rust archive at `target/release/libvd_ffi.a` and the native app at `target/qt6-build/src/app/vedit-app`. Hold the lock for canonical builds, link steps, and CTest runs. The current host uses rootless Docker. Writers can use separate target directories under `target/` with the staged Cargo registry at `/vedit-build/target/cargo-home`.

```sh
VEDIT_SKIP_IMAGE_BUILD=1 VEDIT_QT6_BUILD_JOBS=4 \
  VEDIT_CI_LOG_DIR=target/hierarchy-trace-review/logs/native \
  flock target/qt6-build.lock bash scripts/build-qt.sh --no-test

flock target/qt6-build.lock docker run --rm --network none \
  --mount "type=bind,source=$PWD,destination=/vedit-build" \
  -w /vedit-build vedit-qt6-build:local bash -ec '
    export HOME=/tmp/vedit-review-home XDG_RUNTIME_DIR=/tmp/vedit-review-xdg
    export VEDIT_NO_ENV_AUTOCAPTURE=1 QT_QPA_PLATFORM=offscreen
    export VEDIT_SLANG=/vedit-build/build/slang/out/slang
    export VEDIT_SLANG_SERVER=/vedit-build/packaging/runtime/out/AppDir/bin/slang-server
    export VEDIT_VERIBLE_LS=/vedit-build/target/hierarchy-trace-tools/bin/verible-verilog-ls
    export PATH=/vedit-build/target/hierarchy-trace-tools/bin:$PATH
    mkdir -m 700 "$HOME" "$XDG_RUNTIME_DIR"
    ctest --test-dir target/qt6-build --output-on-failure \
      -R "^vedit-(app-ffi-abi-selftest|slang-build-context-e2e|realtime-depth-switch-e2e|module-closure-e2e|signal-trace(-.*)?-selftest)$"
  '
```

For a Qt-only iteration after producing the intended Rust archive and header, use `cmake --build target/qt6-build --parallel 4 --target vedit-app vedit-signal-trace-selftest vedit-slang-build-context-e2e vedit-realtime-depth-switch-e2e` in the Qt image at `/vedit-build` under the same lock. The canonical tree started with a clean CMake build directory and a cached crate registry. The final run rebuilt the candidate Rust library, linked `vedit-app`, and ran selected native regressions.

## AC1 · Amended per-file native scope

The 4,198-file native fixture includes a 32-stage hierarchy with 4,160 leaves, two owning modules in the active file, a package, an interface, a header, separate configuration and nested-filelist macros, one imported sibling, and an unimported decoy that defines the deliberately missing module. On app `de56b134…`, the settled context had three ordered primary operands (`chain00.sv`, `leaf002.sv`, `active.sv`). Slang retrieved the package, interface and real deeper definitions through a private `-y` lookup generated from authorized sources. The context included all three macros and the include flag, excluded the unrelated sibling and deeper leaf files as primary operands, and did not offer an alias for the unimported decoy. The settled active diagnostic retained the genuine missing module with no boundary or prerequisite errors. It took 3.92 s from import to observing both that context and its correct wire response.

An unsaved edit added a reference to another imported module. The registered context gained `new_child.sv` as its fourth primary operand, retaining both original children. The intended missing diagnostic survived and the HDL file hash stayed unchanged. The editor took 100 ms to dispatch the key burst and 710 ms from the final key to observing the correct context and matching wire response. [Actual app scope and dirty result](amended-current-scope.log) · [Superseded full-context refusal](amended-context-before.log) · [Packaged Slang server control](amended-server-lazy-control.log)

The amended Qt suite initially passed 10 of 10 selected tests, including direct children plus macro-provider context, genuine error in a deeper file, reused context after edit, all 169 inputs for manual lint, and the independent diagnostic fallback. During cold import, however, `de56b134…` briefly showed false missing modules before the module catalog and Slang library were ready. On `c755ceb8…`, 30 sampled native Outline frames showed no false errors. The Outline displayed the pending filelist, catalog and library stages, and the settled compiler context and genuine diagnostic arrived at 4.02 s. The four-primary unsaved child control took 880 ms from its final key on that run. [Native regressions](amended-first-regressions.log) · [Cold Outline before repair](amended-cold-outline.log) · [Cold Outline after repair](amended-cold-gate-outline.log) · [Cold scope and dirty wire](amended-cold-gate-app.log)

With the scoped imported-Slang idle debounce reduced to 350 ms, six steady-state ordinary syntax edits on the 4,194-file timing fixture became visible in 1.15–1.21 s (median 1.175 s). The red gutter marker cleared in 0.38–0.40 s (median 0.385 s), compared with the release median 0.715 s. The rapid burst was 0.590 s and the final key to visible error was another 1.190 s. Key-to-`didChange` for ordinary errors was 0.379–0.420 s. The first matching wire payload followed that message within 1 ms, and the later matching payload before paint arrived 0.545–0.590 s after the edit. The remaining delay includes the editor’s polling and paint. Project-menu clicks about 0.2 s after edits mapped the popup in 10–30 ms. The steady-state phase used 14 `didChange` and 14 synthetic `didSave` messages with no `setBuildFile` or server restart. The on-disk file hash was unchanged. [Optimized latency](amended-current-cadence.log) · [Synthetic wire excerpt](amended-current-cadence-wire.jsonl)

## AC1 · Original full-context experiment

The later user amendment calls for per-open-file realtime scope. The full-context results below are retained as comparison measurements for that superseded approach. Full manual lint still uses the project context.

The frozen and candidate native apps opened the same lower-level `chain31.sv` through a real filelist import in Xvfb/xcb. The generated project contains 194 imported files, 32 chain stages, 160 leaves with 64 declarations each, a package, nested `-F` filelists, an include directory, filelist and configuration macros, and an excluded module with the same name as a genuine missing dependency. The active lower-level file contains an intentionally misspelled port. Another leaf has the separate missing-dependency defect.

| Native app observation | v0.6.2 | Candidate |
| --- | --- | --- |
| Generated Slang compiler context | 64 source operands | All 194 source operands in exact filelist order |
| Include and macro flags | Both macros and include present | Both macros and include present |
| Excluded decoy in compiler context | Absent | Absent |
| Settled Outline for `chain31.sv` | 98 errors including false missing leaf modules, 1 warning | 1 genuine `wrong_port` error, 1 warning |

The native probe samples the private build-context file after explicit import and compares its operands to the generated expected list. The settled Outline text is from the window capture. The app's debug stream also shows transient diagnostics before project context settles, so the `DIAG-ROW` excerpt by itself is insufficient to judge the final Outline. [Released app log](lint-app-baseline.log) · [Candidate app log](lint-app-candidate.log) · [Settled Outline transcript](lint-app-outline.log) · [Relinked app run](app-relinked-lint.log)

The 167-file Qt integration regression covers the genuine deep diagnostic when the corresponding file is active, current-file filtering, the same LSP session on tab switches, and explicit project lint. The other focused tests exercise existing macro overrides, filelist authority, module ownership, application layout, Rust C ABI, and the real Slang context response. Initial checks exposed the `AUTO-VARIANT` and runtime macro-transition regressions. The recorded controls compare the upstream slang-server and the actual patched release server. The final regression run uses the patched release server for realtime cases. [Initial check](lint-first-native.log) · [Second check](lint-second-native.log) · [Server controls](realtime-context-controls.log) · [Final native checks](final-native.log)

## AC2 · Saved signal connectivity

The actual application exercised explicit filelist import, `Show Load Chain`, restart with the same application state, saved HDL updates, explicit Project Refresh, corrupt-cache recovery and a folder-only control. The native fixture is the same size and shape as the AC1 fixture, with valid HDL and a representative load chain from `top.probe_net`.

- Real import publishes a versioned cache with the `VDTRACE1` magic. The CLI wrapper sees a trace elaboration at import and none for later queries or reopen. A separate Module Tree catalog CLI run still occurs at reopen.
- Saving `top.sv` with load target `top.resink` retains the old cache hash and `top.sink` in the trace. An injected compiler failure during Refresh retains the same cache and the same visible trace. A successful Refresh replaces the cache and shows `top.resink`. An invalid cache header starts a fresh elaboration and produces a valid cache. The folder-only run launches no project catalog or trace compiler and creates no cache.
- The five Qt trace regression modes exercise source and load directions, bounded traversal, large AST and file-count cases, superseded refreshes, failures, and active project changes while a request is pending. These use the product’s real trace lane and Slang CLI. [Native lifecycle log](trace-integrity.log) · [Visible endpoint transcript](trace-dialog-endpoints.log) · [Qt traces](final-native.log)

### Timings

Three fresh profiles per revision ran in the same pinned Qt6 image with network disabled, 2 CPUs, a 3 GiB memory limit and Xvfb/xcb software rendering. A private loop sampled mapped X11 windows and cache publication using `/proc/uptime` at 10 ms timestamp resolution. Interactions use XTest on a private display. The shell waits for the editor or cache as specified, then times shortcut dispatch to the mapped trace dialog. Subsequent requests separated by UI settlement time reuse the same signal. No cold OS-cache claim is made. These measurements describe the synthetic project and local machine.

| Measurement | v0.6.2 range | Candidate range |
| --- | ---: | ---: |
| Explicit import click to lower-level UI transition to `top.sv` | 100–130 ms | 100–140 ms |
| Explicit import click to cache publication | No persisted cache | 1,190–1,250 ms |
| First trace after the editor or cache is ready | 610–660 ms | 50–60 ms |
| Repeated trace in one process | 50–60 ms | 50–60 ms |
| Reopen process launch to editor visible | 330–360 ms | 350–400 ms |
| First trace after reopen | 610–680 ms | 50–60 ms |
| Trace compiler executions across import, queries and reopen | 2 per run | 1 per run |

The cold import moves trace preparation ahead of the first request. The first trace latency excludes import, cache preparation and the pre-query settle interval. Candidate caches were about 9.76 MB on the long-path timing fixture. Synthetic input does not establish timing on proprietary designs, production desktop environments, or huge caches. [Released runs 1–3](timing-v062-1.log) · [Run 2](timing-v062-2.log) · [Run 3](timing-v062-3.log) · [Candidate runs 1–3](timing-candidate-1.log) · [Run 2](timing-candidate-2.log) · [Run 3](timing-candidate-3.log)

### 4,194-file native stress fixture

The relinked `vedit-app` (`e3d0e890ac2c4e1f4fc03335918a8bbcbd0d7d39c294f403c5b71847bbeaf73d`) also ran with 32 stages, 4,160 leaf modules and four declarations per leaf. The fixture keeps individually small files and exercises file count, context width and hierarchy depth. The lint and trace timings below come from separate single runs. Each used the same 2 CPU and 3 GiB container bounds, and the measurements can overlap other host activity.

| Check | Observation |
| --- | --- |
| Lint import to editor visible | 120 ms |
| Lint import to complete compiler filelist visible | 1,940 ms. All 4,194 operands matched in order through `leaf4159.sv`, with both macros and the include path. No excluded operands. |
| Settled lower-file diagnostics | 1 genuine `wrong_port` error and 1 warning |
| Lint-run peak memory | App high-water RSS 358,876 KiB. Container cgroup peak 1,579,503,616 bytes. |
| Cold trace import and disk | 4,400 ms to publish a 28,248,734-byte cache |
| Trace query after publication | 50–60 ms to map the dialog for `top.probe_net` |
| Reopen and query | 380 ms to show the editor, 130 and 160 ms for the two queries after reopen. One trace compiler run over both processes. |
| Trace-run peak memory before first quit | App high-water RSS 248,132 KiB. Container cgroup peak 1,327,382,528 bytes. |

The container peak includes the Slang CLI, language server, Qt, Xvfb and filesystem pages charged to the cgroup. The large project has broad fanout at the bottom of the chain. The tested top signal reaches the existing ten-hop presentation bound before that fanout. [Large lint run](scale-lint.log) · [Settled Outline](scale-lint-outline.log) · [Large trace run](scale-trace.log)

### Steady edit responsiveness before the per-file amendment

Six delete-and-restore pairs removed a semicolon from a synthetic declaration in an otherwise valid lower-level `chain16.sv` while the imported 4,194-file project was settled. A transparent wire relay recorded the real Slang diagnostic for that active file. The private X11 probe also observed the red gutter marker after wire arrival and its removal after correction. The relay forwards all packets unchanged, reads a few allowed fields, and writes no HDL or document contents. Neither the script nor the editor wrote the HDL file during the measured edits. The rapid episode alternates ten delete-and-restore pairs 50 ms apart followed by one final deletion. The reported rapid latency starts at the final key.

| Visible latency | v0.6.2 | Original full-context candidate |
| --- | ---: | ---: |
| Error after one edit, median and range | 1.170 s, 1.080–1.190 s | 1.410 s, 1.380–1.490 s |
| Gutter cleared after the correction, median and range | 0.715 s, 0.700–0.780 s | 0.780 s, 0.700–0.790 s |
| Error after final rapid key | 1.210 s | 1.420 s |
| Initial rapid typing before final key | 0.570 s | 0.580 s |
| Steady-state analysis traffic | 14 `didChange`, 14 synthetic `didSave`, 0 build registrations, 0 server restarts | 14 `didChange`, 14 synthetic `didSave`, 0 build registrations, 0 server restarts |

The clear marker can disappear before the final diagnostics payload because the editor clears old rows when a buffer changes. This measurement gates the visible clear on the new active-file wire response. A second six-pair run tracked three stages. The original candidate had 0.707–0.751 s from final key to `didChange`, 0–1 ms to the first matching active-file payload, and 0.662–0.781 s from that payload to the red gutter paint. The first wire payload can be provisional. Three native Project-menu clicks made about 0.2 s after each edit mapped the popup in 0–30 ms on the original candidate and 0–10 ms on the released app, at 10 ms clock resolution. That samples responsiveness early in the edit interval. With six ordinary samples, ranges describe these runs and do not establish a population p95. [Released cadence](cadence-baseline.log) · [Original full-context cadence](cadence-original-full-context.log) · [Released stages](cadence-stages-baseline.log) · [Original candidate stages](cadence-stages-original-full-context.log)

## Repair verification

An additional pre-repair case changes a nested filelist, then runs explicit Refresh with a wrapper that lets real Slang write an AST and returns 61 for the trace invocation. On `e3d0e890…`, the nested filelist edit alone retained the snapshot and compiler count. The failed Refresh subsequently replaced the old cache hash. This conflicts with AC2’s failed-rebuild behavior and is tracked for repair. [Reproduction](changed-filelist-before.log)

In a different case, two source files elaborate 20,000 instances of a leaf module. After reopening, F9 at the leaf declaration took 1.79–1.80 s over three requests before the repair and 60 ms on each of three requests on `2aea9c51…`. Both displayed the signal-instance omission notice. Cold import published a 2,678,293-byte cache in 5.88 s before the repair and 2,678,348 bytes in 6.02 s afterward. This case stresses repeated instances at one declaration. The earlier 4,194-file case stresses imported source count and depth. [Before](fanout-native-before.log) · [After](trace-repair-fanout.log) · [Dialog text](trace-repair-fanout-dialog.log)

The repaired app preserved the previous cache hash and reachable `top.sink` after a changed nested filelist and exit 61. A successful Refresh then published a distinct hash and exposed `top.resink`. When the first import yielded an AST with exit 61, live trace was usable and there was no persisted cache. The native window probe observed the returned endpoints and cache disposition. Coverage of the transient status text belongs to the focused Qt checks. [Changed filelist](trace-repair-changed.log) · [Endpoint observations](trace-repair-changed-dialog.log) · [Initial partial graph](trace-repair-partial.log)

The diagnostic fallback repair passed in an isolated `git archive HEAD` source tree overlaid with the captured lint-owned files and the scoped FFI hunks. That run built with the pinned Rust/Qt toolchains and the CTest-specific Verible-exit fixture selected the real Slang CLI fallback. [Fallback run](fallback-isolated.log)

The bound MPD loops are rooted at the outer checkout. The alternate native commands in this record were run from the task worktree with its image, source and binaries. I used implementation references to design and coordinate those runs, so this review is an independent native verification record with observed runtime evidence. The outer gate and a blind formal verdict are separate.

## Reproduce the native probes

The scratch paths and commands below assume the staged inputs listed above, including the frozen release app copy and the native patched server. Use the Qt image with rootless Docker and copy the host x86_64 `libXtst.so.6` into the scratch build directory. Only synthetic fixtures and selected observations belong in the evidence directory.

```sh
r=target/hierarchy-trace-review
mkdir -p "$r"
cp evidence/hierarchy-trace-20261204/review/repro/* "$r/"
install -m 755 /usr/lib/x86_64-linux-gnu/libXtst.so.6 "$r/libXtst.so.6"
docker run --rm --network none -v "$PWD:/vedit-build" -w /vedit-build \
  vedit-qt6-build:local bash -ec '
    r=target/hierarchy-trace-review
    cc -std=c17 -Wall -Wextra -Wpedantic -Werror "$r/x11-input.c" \
      "$r/libXtst.so.6" -lX11 -Wl,-rpath,\"\$ORIGIN\" -o "$r/x11-input"
  '
scratch=$(mktemp -d "$r/repro.XXXXXX")
cp target/qt6-build/src/app/vedit-app "$scratch/vedit-app"
docker run --rm --init --network none --cpus 2 --memory 3g --pids-limit 256 \
  -e QA_CAPTURE=1 -e QA_PERSISTENT=1 -e QA_INTEGRITY=1 \
  --mount "type=bind,source=$PWD,destination=/vedit-build,readonly" \
  --mount "type=bind,source=$PWD/$scratch,destination=/qa" \
  -w /vedit-build vedit-qt6-build:local bash -ec '
    r=target/hierarchy-trace-review
    bash "$r/make-hierarchy.sh" /qa/fixture
    xvfb-run -a --server-args="-screen 0 1600x1000x24" timeout --kill-after=2 115s \
      bash "$r/measure-trace.sh" /qa/vedit-app /qa/fixture /qa
  '
```

For AC1, replace `measure-trace.sh` with `native-lint-context.sh` in a fresh scratch directory. For the frozen trace timing control, use the frozen app and omit the three `QA_` variables. For timings, capture only the structured measurements and run the same staged source path for all repetitions. To generate the 4,194-file case, pass `QA_FANOUT=4160` and `QA_DECLARATIONS=4` into the container. Set `QA_REQUIRE_FULL_CONTEXT=1` and `QA_SETTLE_SEC=12` for the lint probe, or `QA_PERSISTENT=1` and `QA_CACHE_WAIT_SEC=60` for the trace probe.
