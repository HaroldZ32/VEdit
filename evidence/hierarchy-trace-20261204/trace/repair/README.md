# Saved trace regression repairs

## Bounded queries

The release-candidate walk visited 20,000 matching instance anchors in the Rust regression. It also reached malformed JSON placed after 20,000 duplicate edge rows. The repaired walk resolves at most 256 distinct anchors plus an omission sentinel, reads at most 1,024 raw anchor rows and examines at most 2,048 raw edge rows per query, with one lookahead record per exhausted range. An exact declaration uses a binary search for the last matching record. Query output signals omitted instance matches or a raw scan limit. Raw scan exhaustion does not claim additional distinct endpoints. The stable ordering of returned records follows the existing index order. [Failing controls](fanout-red.log) · [Passing graph tests](rust.log)

The independent Xvfb run queried `leaf.x` after reopening a two-file project with 20,000 elaborated instances. Before the repair, three F9 requests took 1.79–1.80 s each. With the repair, each showed the result in 60 ms, including the instance omission notice. The packed graph was 2,678,348 bytes. [Independent fanout measurements](../../review/trace-repair-fanout.log)

## Saved-generation behavior

- A successful Slang invocation can replace the cache only after the worker validates HDL stamps and exact fingerprints of the list bytes it expanded. The fingerprints include nested `.f` paths. The Qt watcher marks a saved nested-filelist change stale, and an explicit Refresh is required to apply its edited file set. The native race test holds Slang after the real AST is written, edits the nested list, and checks that the old active index and cache bytes are retained. The next Refresh adopts the new entries. [Native regression](native.log)
- When a refresh fails after the effective inputs change, the old complete graph remains active for the same root and is labeled as the previous snapshot. It is retired on project switch. The independent run preserved the cache hash and old result when Slang generated an AST then exited 61, replaced the graph on a successful refresh, and recovered after corrupting the cache. [Independent refresh regression](../../review/trace-repair-changed.log)
- If the first elaboration exits nonzero with a usable AST, the worker makes its temporary graph queryable and reports that connections may be incomplete. A partial graph never replaces a complete saved graph. An initial partial graph is rebuilt on reopen. [Rust C ABI regression](rust.log) · [Independent partial graph](../../review/trace-repair-partial.log)
- A native regression saves a different token at the original coordinates and confirms the driver action refuses the old anchor without changing the editor position. The check uses the current token spelling and the saved signal path. It cannot infer changed semantics when the identifier spelling and coordinates are both unchanged. [Native regression](native.log)

## Deferred results and bounded-width notice

The native selftest holds the real Slang process after writing its AST, starts a driver trace on `first`, and saves `fifth` at the same caret before releasing the process. Before the fix, the result jumped to the saved driver in `leaf.sv` at line 1, column 57. The width-notice control also failed on a hop containing 11 reported endpoints and omitted matching instances. A deferred request now checks its view, document, URL, caret, and line before using the result. During index preparation the status reports that the request is waiting. A width stop with omitted instances describes the displayed endpoints as belonging to the sampled instances. All six targeted native Qt tests passed in 43.53 s on the rebuilt application and selftest. [Reproduction](deferred-red.log) · [Final targeted suite](deferred-green.log)

## Integrated held-refresh fixture

The exact integrated default test reproduced a missing held-AST marker after Preferences saved the shortcut. The project model had already expanded the expected seventh member. The instrumented reproduction showed the shell had selected `/vedit-build/build/slang/out/slang`, even though the controlled fixture expected its `trace-slang` wrapper. The diagnostics settings reload republishes the resolved compiler path. The earlier passing run started the nested refresh before that reload, which left the temporary shell property in force.

The fixture now writes the wrapper to `tools.slang` through the settings service in its temporary profile, waits for the production selection, and checks the selected compiler immediately before the held refresh. The same real compiler writes the AST and dependency data underneath the wrapper. The test still requires the marker, edits the nested filelist after expansion, compares the retained cache bytes, and requires a successful refresh to adopt the racing entry. All six trace modes passed in 45.52 s. Three additional default-mode repetitions passed in 19.79 s total. Each of the four default runs reached the barrier, retained the previous graph and byte-identical cache, and then adopted the new file on retry. The application hash stayed `f1d7490b6c8c3c76a9195dff5672af588f4cc12099193c6e894bc23a3975f1cb`. [Instrumented failing run](wrapper-red.log) · [Integrated rerun](wrapper-green.log)

## Commands and bounds

Run in the task worktree with the pinned Rust image and the real CLI.

```sh
docker run --rm --network none -v "$PWD:/vedit-build" -w /vedit-build \
  -e CARGO_HOME=/vedit-build/target/cargo-home \
  -e CARGO_TARGET_DIR=/vedit-build/target/trace-rust \
  -e VEDIT_SLANG=/vedit-build/build/slang/out/slang vedit-build:local bash -ec '
    cargo test --locked --offline -p vd-config --lib filelist
    cargo test --locked --offline -p vd-deeplint --lib hierarchy
    cargo test --locked --offline -p vd-ffi --lib project::
    cargo test --locked --offline -p vd-ffi --test trace_saved -- --nocapture
    cargo clippy --locked --offline -p vd-config -p vd-deeplint -p vd-ffi --all-targets -- -D warnings
  '
```

The native suite uses CMake and CTest under `flock target/qt6-build.lock`, in `vedit-qt6-build:local` with `QT_QPA_PLATFORM=offscreen` and the staged Slang/Verible tools. Rebuild `vedit-app` and `vedit-signal-trace-selftest`, then run `ctest --test-dir target/qt6-build -V -R '^vedit-signal-trace(-.*)?-selftest$'`. An intermediate attempt to relink against concurrent diagnostics edits stopped in `project_realtime_context.h` before running tests. The Rust run passed 25 filelist, 18 hierarchy, 16 project ABI, and 2 trace ABI regressions. Clippy passed with warnings denied. The first native repair suite passed all five then-registered modes in 44.11 s. The final suite passed all six modes in 43.08 s, including the partial-index tooltip, compiler caveat in the result dialog, and real driver edge. The 4,104-file fixture completed background import in 3.857 s and successful refresh in 3.864 s in that run. The final log records the integrated application and selftest SHA-256 values. [Rust and Clippy](rust-final.log) · [Final Rust provenance check](rust-followup.log) · [First native repair suite](native.log) · [Final native suite](native-complete.log) · [Intermediate build](native-final.log)
