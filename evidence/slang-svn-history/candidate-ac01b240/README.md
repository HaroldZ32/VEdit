# T2 candidate against the T9 native workload

The tested app SHA-256 was `ac01b240553433b5787ee3f4502d04d17dcbb0dccd186093f55e2bd87a74e346`. It was copied before the shared build could replace it. The pinned image, packaged slang-server and 3 GiB and two-CPU container bounds match the T9 baseline. The reproduction commands and synthetic fixture parameters are in [the baseline recipe](../baseline/README.md).

| Observation | T9 cached pre-fix app | Candidate `ac01b240` |
| --- | --- | --- |
| Standalone with 7,417 unrelated files | Initialize 213.60 ms, one open, outline 0.23 ms, exit 0 | Initialize 3.56 ms, one open, outline 0.27 ms, exit 0 |
| Settled 65-file linked project session | 64 opens and 12,024,868 LSP body bytes before build configuration | One open, `top.sv`, and 1,574 LSP body bytes before build configuration |
| Settled project build and outline | No reply to build configuration in 14.32 s of observed wire traffic. No outline request sent in the 24 s hold. | Build configuration 12,622.53 ms. Outline replied in 77.98 ms with one result. |
| Project diagnostic control | Intentionally unknown module reported | Intentionally unknown module reported. The settled server published three diagnostics for `top.sv` after an earlier transient session sent 66. |
| Project stress process exit with wire relay | Exit 0 | The 32 s outer timeout returned 124. The settled session emitted no shutdown or exit frame. |
| Three-file project and small standalone controls | Both exited 0 and returned outline | Both exited 0 and returned outline. Each session opened one document. |

A matched repeat used the packaged server directly, with `VEDIT_BYPASS_LSP_TAP=1` in the same native runner. The baseline exited 0 after 24 s. This candidate again hit the 32 s outer timeout and returned 124. Both small controls and the large standalone control had exited normally. See `direct-close.log` for the direct-server status.

These results are for the named candidate. The synthetic project generated many unused-variable diagnostics to stress the queued work. The table distinguishes the settled project session from the initial transient session, which also returned outline on both binaries. For output and timing details, see `native-comparison.log` and `project-stress-wire.jsonl`.
