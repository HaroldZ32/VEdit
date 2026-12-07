# Ordered macro providers and the project outline

Tested from checkout base `2fc6ed64f8b994bc7190b3c0e19180e1417f5689` with Qt 6.10.2, KF6 6.24.0, Slang CLI `12.1.0+0`, and `slang-server 0.3.1+2ad996f-vedit.9ca1b597c400`. The Qt build used `vedit-qt6-build:vepk-candidate-20261205` (`sha256:eef5d09cf639998ef7d3834fc8f9d41e71f1f947be1afa2f673e14b07fca1050`).

## Cause

`AppRun` sets `LD_LIBRARY_PATH` and `LOCPATH` for the packaged Qt app. The C++ macro reader passed those settings to the Slang CLI, whose ELF interpreter is the host loader. On CentOS 7 the real CLI exited 1 with `GLIBC_2.35 not found` when it inherited the Ubuntu 2.43 libc. The same command returned `ORDERED_WIDTH 8` with the host environment. In the Qt app, a failed macro read prevents the active file from reaching Slang's symbol and diagnostic analysis. The macro subprocess now removes both overrides, as the existing lint, catalog, and LSP launchers do. [CentOS 7 CLI control](loader-control.log)

The CLI ran `slang --single-unit --macros-only /probe/providers/z_defines.sv /probe/providers/a_override.sv` in `docker.m.daocloud.io/library/centos:7`. `z_defines.sv` defines `ORDERED_WIDTH` as `3` and `a_override.sv` undefines it and redefines it as `8`. The failing invocation set `LD_LIBRARY_PATH=/probe/packaged-lib` and `LOCPATH=/probe/packaged-locale`. The control used the CentOS host defaults.

## Pre-fix coverage

The existing context, hierarchy, depth-switch, and reparse CTests passed on the pre-fix build. They exercised ordered macro inheritance, source-local macro values, active-file diagnostics, and recovery from a skipped library alias. They ran with normal loader settings. The new test poisons the CLI subprocess's loader path after Qt starts, imports the actual filelist, opens the active document, and checks the names and messages in the outline's two visible Qt models. It uses a deliberately incompatible `libc.so.6` so the child launch failure is deterministic even on a modern build host. [Existing baseline CTests](baseline-existing.log)

The pre-fix run displayed zero outline rows with the reason `Slang could not read the ordered macro providers` and rendered zero issue rows. The test selected the real Slang CLI and language server. [Failing Qt run](red.log)

## Fixed behavior

The five outline rows were `active_outline`, `ordered_payload`, `sink`, `genuinely_missing`, and `u_missing`. The issue tree displayed `cannot refer to element 8 of 'logic[7:0]'`, proving the later macro provider supplied width 8, and `unknown module 'genuinely_missing'`, proving active-file diagnostics stayed live. The regression and all five existing CTests passed offscreen. The same assertions passed with only the two Slang programs available and on a real X11 display served by Xvfb. [Passing CTests](green.log) · [Slang-only control](green-slang-only.log) · [X11 run](xcb.log)

Run the regression from the same versioned Qt build container with `VEDIT_SLANG` and `VEDIT_SLANG_SERVER` resolving to the real tools. The CTest environment selects offscreen Qt. For an X11 check, start Xvfb with `-displayfd` to obtain its ready display number and set `DISPLAY` to that number before running the same test executable.

```bash
ctest --test-dir target/outline-debug/qt --no-tests=error -V \
  -R '^vedit-realtime-ordered-macro-providers-e2e$'
ctest --test-dir target/outline-debug/qt --no-tests=error --output-on-failure \
  -R '^vedit-(realtime-(context|hierarchy|depth-switch)|reparse-fallback)-e2e$|^vedit-workspace-diagnostics-selftest$'
DISPLAY=:100 QT_QPA_PLATFORM=xcb VEDIT_NO_ENV_AUTOCAPTURE=1 timeout 25s \
  target/outline-debug/qt/src/app/workspace-lane-diagnostics/vedit-realtime-context-e2e \
  --ordered-macro-providers
```

## Follow-up for large inputs and real macro failures

The follow-up ran on the shared worktree at `211463f` with the loader and outline changes applied. On the pre-fix build a test wrapper delegated catalog and other invocations to real Slang and failed only macro queries with exit 23. The Qt outline had zero rows and showed the generic error. A second case reproduced it with 8,200 ordered providers and 2,458,893 bytes of argv paths. [Failing follow-up CTests](t5-red.log)

The same 8,200-provider list now succeeds in one Slang invocation and yields `SCALE_WIDTH=8200`. Its last provider gets the winning definition through a relative include directory containing spaces, apostrophes, and a literal `$`. This checks argument quoting and retention of the original working directory. [Passing follow-up CTests](t5-green.log)

When the macro command genuinely fails, the outline uses declarations parsed from the active buffer. The status names the child exit and stderr. The issue area is suppressed until project-context analysis succeeds. The real Qt test verifies `active_outline` at line 1, then changes the unsaved text to `edited_outline` while the failure remains. After removing the failure and editing again, the normal outline returns five rows and the issue tree displays both the width-8 diagnostic and the real missing-module error. The earlier failed library preparation is rebuilt and its warning clears. The source-only fallback does not resolve macro expansions or evaluate conditional branches. [X11 Qt regression](t5-xcb.log) · [Source-only panel on X11](t5-source-outline-xcb.png)

A standalone Qt probe of the production macro launcher also checked a missing executable, a stalled process, and an exit with more than 512 bytes of stderr. It observed an actionable launch error, a 30.032-second timeout with no running-process destructor warning, and bounded error detail with an ellipsis. The timeout is per macro subprocess and runs off the GUI thread. [Launcher failure probe](t5-timeout.log)

```bash
ctest --test-dir target/outline-debug/qt --no-tests=error -V \
  -R '^vedit-realtime-ordered-macro-(providers|failure|scale)-e2e$'
```

The Simplified Chinese catalog compiled with `lrelease`. A Qt probe loaded the resulting QM and looked up the source-only status and macro error in the `VEdit` context.
