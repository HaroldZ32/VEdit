# T12 heavy-project close diagnosis

The immutable candidate executable was `ac01b240553433b5787ee3f4502d04d17dcbb0dccd186093f55e2bd87a74e346`. Both runs used the T9 linked 65-file project with 9,000 declarations per generated child, the pinned Qt build image, two CPUs, 3 GiB of memory, and the packaged slang-server connected directly. Qt used its offscreen platform with isolated settings and a 24 s hold.

**The Qt diagnostics refresh timer occupied the main thread beyond the exit deadline.** In the natural run the app reached 549,004 lower diagnostics. Its main thread remained runnable and accumulated CPU from 10 to 62 seconds across the 32–85 s samples. During the same interval `vd-lsp-session` was idle in `ep_poll` and the real server was waiting in `anon_pipe_read`; both stayed at nine accumulated CPU seconds. The app ran until the observer sent SIGTERM at 90 s, yielding status 143. Its eventual unassisted exit time is unknown.

A second run stopped the main thread under GDB approximately 32 s after entry. The stack showed `QList<DiagnosticEntry>::removeAt` moving array entries through `QGenericArrayOps::erase`, called by `DiagnosticsController::collectLspDiagnostics` at the candidate's `diagnostics_controller.cpp:1161`. Its caller chain was `refresh` → the diagnostics integration callback → `QTimer::timeout`. The removal work held the UI event loop. The debugger then intentionally stopped the app after collecting the stack. See `main-thread-stack.log`.

The direct-server T9 comparison had previously observed normal exit at 24 s for the pre-fix binary and the 32 s outer timeout for the candidate on the same fixture. Small project and standalone controls exited normally. The receiver was active earlier in the natural run, followed by the idle worker and server during the long main-thread phase. No GUI edit or Xvfb was involved in either T12 run.

## Reproduce the natural run

Use the [checkout-local native runner](../reproduce/README.md) with the frozen `ac01b240` binary, fixture parameters `7417 65 9000 60` and a 24,000 ms hold. Set `VEDIT_REPRO_DIRECT=1 VEDIT_REPRO_MARGIN_S=66` to connect the server directly and allow up to 90 seconds. The original passive sampler recorded wall-clock elapsed seconds, accumulated CPU, RSS in KiB, and wait channel without attaching to the process.

The symbolic run launched GDB as the parent of VEdit and injected a debugger-only SIGSTOP after 32 s. `close-stack.gdb` disabled debuginfod and captured the main thread and short worker stacks. The source locations in its output are from the immutable candidate's debug symbols. The full diagnostic trace was kept in ignored scratch because it was about 77 MB. `diagnostic-counts.log`, `trace-size.log`, and `thread-samples.log` preserve the relevant observations.
