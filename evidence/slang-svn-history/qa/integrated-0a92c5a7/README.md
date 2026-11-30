# Native QA for integrated app 0a92c5a7

The copied app SHA-256 was `0a92c5a75683d8c67538d3d89ebe5c11b2247f73c5c0ff3c1b4fa0e6820da537`, and the contemporaneous release FFI archive SHA-256 was `9c93d0cd615975f5560a200d0c465757c25f71c751249e84e3a59342115485bf`. The checkout HEAD at copy was `d02841fe56b7bf310522e5f1abbb244f36217e34`. The app includes the subsequently supplied T2 and T13 working-tree changes. Tests used the immutable app copy, packaged slang-server, pinned image and fixtures from the [baseline recipe](../../baseline/README.md).

| Real Qt workload | Observed result |
| --- | --- |
| Standalone, 7,417 unrelated files | Isolated context, 2.92 ms initialize, one `didOpen`, one `didChange`, final outline result in 0.67 ms, normal exit. |
| Small three-file project | Both sessions opened one document and returned active outline, normal exit. |
| Linked 65-file project, 10,500 declarations per generated child | Settled session initialized in 190.31 ms, opened only `top.sv`, obtained build-configuration response in 13.33 s, and returned one outline result in 39.87 ms. The intended missing-module diagnostic was observed. |
| Exit of the same linked project | With the real wire relay the app reached the 46 s process timeout after a 38 s hold. With the packaged server connected directly, it exited 0 at 49 s, also with a 38 s hold. The Qt main thread was still runnable at t+40 while the LSP worker and server were idle. |

The heavy run restored outline but still delayed exit by approximately ten seconds beyond the intended hold. The app emitted successive diagnostic publications from tens of thousands to hundreds of thousands of rows. The relay run produced 1,123,632 per-row log lines, about 163 MB. The direct run produced about 222 MB of app log. Full logs remain in ignored scratch. See the preserved [wire summary](native-wire-summary.log), [row counts](current-file-row-counts.log), and [direct process samples](direct-thread-samples.log).

The X11 input run focused the actual active editor and pressed F12. The real server resolved standalone `active.sv` to `probe_child.sv` and project `top.sv` to `leaf.sv`. After each jump, a deliberate unsaved `qqq` edit produced `didChange`, and Outline displayed `expected a declaration name` for the target file. Both target files retained their original disk SHA-256 hashes. The initial filelist view showed the imported include path, `PROBE_WIDTH=8` and the intended missing-module error. Both edited UI runs retained unsaved changes and were stopped at the runner's process limit. [Project filelist](x11-project-filelist.png) · [Project unsaved edit](x11-project-unsaved.png) · [Standalone unsaved edit](x11-standalone-unsaved.png) · [Protocol summary](x11-interaction-summary.log)

To rerun the exact heavy case, follow the [checkout-local load recipe](../../reproduce/README.md) with this app binary, the 65-file threshold fixture and a 38,000 ms hold. For direct-server timing with the longer bound, set `VEDIT_REPRO_DIRECT=1 VEDIT_REPRO_MARGIN_S=22` in the same recipe. Use two CPUs and 3 GiB in the pinned container.
