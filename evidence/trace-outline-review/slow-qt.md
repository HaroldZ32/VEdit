# Slow signal trace through the Qt action (T9)

**PASS.** The live Qt window reported `Preparing the project signal index…` at 30.442 seconds and `Project signal index is ready.` at 31.106 seconds after importing `tests/fixtures/signal_trace/sources.f` through the normal project model. The isolated settings selected a shell wrapper that waited 31 seconds only for the saved trace compiler call with `--Mall`, then executed pinned Slang `12.1.0+0`. The import expanded three HDL source files. [Raw output](slow-qt-action.log)

The probe sent Shift+F7 to the real editor at `merged` in `top.sv`. The registered action fired once and the **Show Driver Chain** results window opened in 57 ms. The four-column tree contained both of these connections. It also showed both branches continuing through the assignments and input ports.

| From signal | To signal | Connection | Source location |
|---|---|---|---|
| `top.u0.q` | `top.first` | `Port q (Out)` | `leaf.sv:1:57` |
| `top.u1.q` | `top.second` | `Port q (Out)` | `leaf.sv:1:57` |

Pressing Enter on the first row opened `leaf.sv` at line 1, column 57 in KTextEditor. The complete invocation took 38.66 seconds including the compile and exited 0.

## Reproduction

Run from the nested checkout. First build the isolated Qt trace target as in [the build log](trace-qt-build-retry.log). The probe uses that target's compiler flags and linked libraries while writing its own object, link dependency file, and executable. The original selftest binary had SHA-256 `fe02f6653b450b5653b9ff065d1d8a9176342f311378a11103ca5ab0af398a85` before and after. The run used trace revision `211463f95c436c713d55843eaa4e53f8a217d34d`, Qt 6.10.2 and KF6 6.24.0. The wrapper verifies that its delay ended, and the probe checks that a new project index is ready no earlier than 31 seconds.

```bash
mkdir -p target/trace-outline-slow-qt
cp evidence/trace-outline-review/slow-qt-probe.cpp target/trace-outline-slow-qt/probe.cpp
cp evidence/trace-outline-review/slow-qt-run.sh target/trace-outline-slow-qt/run.sh
docker run --rm --network none \
  -v "$PWD:/vedit-build:ro" \
  -v "$PWD/target/trace-outline-slow-qt:/vedit-build/target/trace-outline-slow-qt" \
  -w /vedit-build \
  sha256:eef5d09cf639998ef7d3834fc8f9d41e71f1f947be1afa2f673e14b07fca1050 \
  bash target/trace-outline-slow-qt/run.sh
```

This run used a representative fixture, controlled delay, and Qt synthetic keystrokes on X11 under Xvfb. It exercised the product editor, project, trace and results window components. The user's filelist and the release package remain outside this result.
