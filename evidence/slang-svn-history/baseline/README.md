# T9 pre-fix slang baseline

The checkout HEAD at capture was `2a620f5dd97c5ea5d5430a45469034d0e4be0caf`. The cached native app was copied before the shared rebuild and matched the earlier T7 binary, SHA-256 `1e78d722c86b8d0a839eaa9e1be83359f5d8bcdefa21f940ce9b223119681498`. Its cached build provenance was unavailable. The native Qt context selftest binary SHA-256 was `d592378f3d935fefa127a86d4d5d9f866936d0564aa995380377a9936cc55d42`. Both ran with the packaged `slang-server` 0.3.1+ (`134f4d0b495bb271bf701b109346ee0b28a348da4388cc408e0b85c191b66459`) and the pinned Qt image from the T7 environment record.

## Native application observations

The fixture contains synthetic SystemVerilog. The executable launched through its normal positional-file or `--project` entry, opened a real editor and selected slang. A transparent stdio relay forwarded real server messages and measured their boundaries. The relay recorded method names, timings, file basenames and counts without retaining document text. Runs were serial in an offline container limited to two CPUs and 3 GiB. App state and fixture directories were separate per run.

| Case | Native baseline observation |
| --- | --- |
| Standalone control | Initialize reply in 9.77 ms. One document opened. Outline returned one symbol in 0.42 ms. |
| Standalone with 7,417 unrelated files, 60 declarations each | Initialize reply in 213.60 ms. One document opened. Outline returned one symbol in 0.23 ms. The synthetic tree reproduced increased initialization work below the reported 10 s timeout. |
| Three-file project control | Both project-context sessions opened three files and returned the active outline. The final `workspace/executeCommand` replied in 5.07 ms and outline replied in 0.34 ms. |
| Linked 65-file project with 9,000 declarations in each of 62 generated children | The transient single-document session returned an outline. The settled project session sent 64 `didOpen` messages totaling 12,024,868 LSP body bytes. Its next `workspace/executeCommand` had no reply in 14.32 s of recorded wire traffic, and that session sent zero `documentSymbol` requests during the 24 s app hold. The real server sent multi-megabyte warning notifications for opened children. |

The linked-project workload reproduced outline starvation in the native app. The captured stall was before the outline request had been sent. The report of a 15 s timeout on an already-sent `documentSymbol` describes a distinct stage. The earlier volume-only variant contained unrelated rather than linked definitions and opened at most two documents, so it did not exercise this queue.

The real Qt context selftest passed 11 checks. It observed unresolved include/macro diagnostics before build-context configuration, resolved both after configuring the filelist, read `top` and `data (logic [8-1:0])` from outline, then observed `expected ';'` after an unsaved edit. This test uses the real server and covers those semantics on a small input.

## Direct protocol observations

A separate stdio client drove the same packaged server. The standalone fixture produced an explicit crawl and index of 7,420 files, including the three fixture files. The initialize request returned in 148.7 ms.

With the linked project, applying `slang.setBuildFile` and waiting for the response before sending outline gave 76.5 ms for one open and 99.2 ms for 65 opens. Both runs spent several seconds in the build configuration request first. In a separate queued probe, the client sent 65 opens, then queued `slang.setBuildFile` and `documentSymbol` together. The outline reply took 14,802 ms at two CPUs. The dense fixture generated 558,002 diagnostics for the opened hierarchy, an intentionally severe synthetic case. Repeating the queued probe with 10,500 declarations per generated child produced 651,002 diagnostics and crossed the 15,000 ms `documentSymbol` deadline. This confirms the deadline at the wire under a bounded synthetic workload. It does not establish the declaration or diagnostic counts in the user's project.

An X11 input probe against the small project reached the selected real server with a `textDocument/definition` request. The response contained zero locations, and the subsequent injected keystroke did not produce a `didChange` frame. The native context selftest above established the unsaved-edit path separately.

## Reproduction and candidate comparison

Use the [checkout-local fixture and runner](../reproduce/README.md) with the frozen baseline binary and packaged server. In the pinned container, set `repro`, `work`, `app`, `server`, and `slang` as in that guide. Use these parameters for the original paired measurements.

```sh
python3 -B "$repro/workload.py" "$work/paired-control" 0 3 20 1
python3 -B "$repro/workload.py" "$work/paired-stress" 7417 65 9000 60
bash "$repro/run-native.sh" "$app" "$server" "$slang" "$work/paired-control" standalone 2000 "$work/runs"
bash "$repro/run-native.sh" "$app" "$server" "$slang" "$work/paired-control" project 3500 "$work/runs"
bash "$repro/run-native.sh" "$app" "$server" "$slang" "$work/paired-stress" standalone 13000 "$work/runs"
bash "$repro/run-native.sh" "$app" "$server" "$slang" "$work/paired-stress" project 24000 "$work/runs"
```

Pass the candidate binary to make a paired comparison with these parameters. Compare the settled project session separately from the transient single-file session. The [direct server replay](../reproduce/README.md#replay-the-server-side-queue) covers the 65-open sequence, the 10,500-declaration deadline case, and the unscoped standalone control. The native context selftest uses `QT_QPA_PLATFORM=offscreen`, a private `XDG_RUNTIME_DIR`, the pinned `VEDIT_SLANG` and the packaged `VEDIT_SLANG_SERVER` directly.
