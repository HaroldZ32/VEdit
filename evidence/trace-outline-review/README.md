# Independent trace and Outline verification (T3)

The checks ran in `.mpd/trace-outline-checkout` based on `2fc6ed64f8b994bc7190b3c0e19180e1417f5689`. The checkout contained the trace and ordered-provider changes. The trace change was committed as `211463f95c436c713d55843eaa4e53f8a217d34d` during the review. The first two X11 runs used the ordered-provider test binary with SHA-256 `89c3762f7b9bc0686c5766e5d5adbdf71a4a1a472307758fa694ba6bf94b1951`. Compiler versions, hashes and the Outline worktree diff fingerprint are in [inputs.txt](inputs.txt).

## Trace

`CARGO_HOME=target/trace-cargo CARGO_TARGET_DIR=target/trace-debug VEDIT_SLANG=<checkout>/target/outline-debug/bin/slang cargo +stable test --offline --locked -p vd-ffi --test trace_saved -- --include-ignored --nocapture` used Cargo and rustc 1.99.0 and pinned Slang `12.1.0+0`. All six tests passed in 65.86 s, exit 0. The fixture waits 31 s before invoking the real compiler. The saved and legacy C ABI entry points returned the expected driver after 31.019 s and 31.016 s, respectively. Both entry points reported `slang timed out at 0.15 seconds (150 ms)` when given that explicit budget. Releasing an in-flight saved trace reaped the compiler in 1 ms. The lane's prerepair run reported `slang timed out at 30 seconds (30000 ms)` at 30.003 s. [Independent run](trace.log) · [Prerepair run](../trace-deadline/before.log)

The reviewer also built `vedit-signal-trace-selftest` with Qt 6.10.2, KF6 6.24.0 and the current Rust static library in the pinned Qt image. `vedit-signal-trace-selftest tests/fixtures/signal_trace target/outline-debug/bin/slang` finished with `failures=0` in 8.32 s. It exercised the actual project import, the trace actions, and project switching while a trace was pending. The initial container run with an explicit UID could not write the CMake directory on rootless Docker. The image's default UID resolved it. [Build](trace-qt-build-retry.log) · [Initial build attempt](trace-qt-build.log) · [Qt selftest](trace-qt.log)

An extra T3 run attempted the same Qt selftest with a wrapper delaying `--ast-json` by 31 s. Background preparation had started and the UI still read `Preparing the project signal index…` when the harness failed its import assertion at 20.78 s and exited 1. [Delayed selftest attempt](trace-qt-delayed.log)

The separate T9 X11 probe kept the normal import and trace action and allowed more time for the saved trace compiler call. The status showed `Preparing the project signal index…` at 30.442 s and `Project signal index is ready.` at 31.106 s. Shift+F7 opened **Show Driver Chain** in 57 ms. The window showed `top.u0.q` → `top.first` and `top.u1.q` → `top.second`, both `Port q (Out)` at `leaf.sv:1:57`. Enter on the first endpoint opened the editor at that file and position. The probe exited zero. [T9 method and reproduction](slow-qt.md) · [Live Qt trace output](slow-qt-action.log)

## Ordered macro providers and Outline

The pinned CLI on CentOS 7 (glibc 2.17) reproduced a child process exit 1 with `GLIBC_2.35 not found` when given the incompatible packaged libc using `LD_LIBRARY_PATH` plus the packaged `LOCPATH`. Clearing both overrides made the ordered `z_provider.sv`, `a_provider.sv` invocation emit `ORDERED_WIDTH 8`. Reversing the providers emitted `ORDERED_WIDTH 3`. The negative and order controls all behaved as expected. [Independent loader check](outline-loader.log)

The prerepair Qt fixture reported zero symbols, zero diagnostics and `Slang could not read the ordered macro providers`. Older CTests for realtime context, hierarchy, depth switching and reparse passed on that revision with normal loader settings. The new fixture exercised the imported filelist with the incompatible child loader path after startup. [Prerepair Qt run](../outline-ordered-macro-providers/red.log) · [Previous tests](../outline-ordered-macro-providers/baseline-existing.log)

On the fixed Qt build, the reviewer ran `vedit-realtime-context-e2e --ordered-macro-providers` against Xvfb with Qt 6.10.2, KF6 6.24.0 and real `slang-server 0.3.1+2ad996f-vedit.9ca1b597c400`. With Verible `v0.0-4298-g085eef05` also present, the exit was 0 in 1.68 s. The Outline showed `active_outline`, `ordered_payload`, `sink`, `genuinely_missing` and `u_missing`. The status reported that the saved `active.sv` was analyzed with four diagnostics. The Issues view displayed these rows. [Independent X11 run](outline-displayfd-all-tools.log)

| Location | Message | Code |
|---|---|---|
| `active.sv:3:31` | cannot refer to element 8 of `logic[7:0]` | `index-oob` |
| `active.sv:4:3` | unknown module `genuinely_missing` | `slang` |
| `active.sv:2:30` | variable `ordered_payload` is never assigned a value | `unassigned-variable` |
| `active.sv:3:8` | unused net `sink` | `unused-net` |

With only the Slang tools available, the same models populated and the test exited 0 in 1.96 s. In that configuration the status retained the startup Verible-unavailable message even with Slang live and four visible issues. The initial `xvfb-run` wrapper stalled before Qt launched and was stopped. The successful X11 runs started Xvfb with `-displayfd` and waited for its display number. [Slang-only control](outline-displayfd.log) · [Initial wrapper attempt](outline-xcb.log)

The four existing realtime context, hierarchy, depth-switch and reparse CTests also passed in the same pinned image (21.68 s, exit 0). [Focused CTest run](outline-adjacent.log)

On final revision `cf44fa269cefab5d963e569cb932f257abc31849`, the independent T6 rerun passed the ordered-provider, failure and scale tests. X11 showed source-derived symbols throughout the failure and restored all four diagnostics after recovery. The macro scope test processed 8,200 ordered providers and returned `SCALE_WIDTH=8200`. [T6 results and commands](final-outline.md)

The frozen MPD verification loop was bound to the reviewer. Its gate table has no entry for the focused nested checkout commands, so this report records the direct behavioral verdict and does not claim an MPD PASS record.

The checked HDL projects were representative fixtures. The review had no copy of the user's project or its imported filelist. The delay was controlled and included real elapsed time and real pinned Slang execution. No release package was built or installed. The X11 diagnostic check exercised the real Qt models with synthetic interaction through the regression harness.
