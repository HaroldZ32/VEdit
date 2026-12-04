# Formatter settings restart regression

The hosted Qt job on `37be163` failed only `vedit-workspace-settings-selftest` (#103) out of 107 tests. The unchanged test reproduced on the first local run in the pinned Qt6 image. The before and after runs below use the same `vedit-qt6-build:local` image (`sha256:675ee2a62f2518aae8a61905e4c28c40dc1f780e75afb007082dca4bc6f9daf5`). [Hosted job](https://github.com/HaroldZ32/VEdit/actions/runs/47092014002/job/144205692205)

## Cause

Changing the formatter controls submitted overlapping full TOML snapshots as independent Rust worker jobs. A syscall trace showed those writers opening and truncating the same `a4-format.toml.tmp`. When one job renamed it, another could receive `ENOENT`. Qt kept only the newest load and save job IDs, so a successful `flush()` meant only the tracked jobs had drained.

The failing fixture held no persisted format keys at the pre-flush observation and 22 of 23 keys immediately after flush. Reopening left the same 22-key file. The missing setting was `format.port_declarations_right_align_unpacked_dimensions = "true"`. Restart values and argv failed, while the idempotence check passed because it saved the already incomplete reopened snapshot.

The Rust service now processes settings reads and writes in submission order across service handles while keeping disk I/O on a worker. Qt delivers every tracked completion in order. Each atomic save opens its own sibling temporary file with exclusive creation, which also prevents independent processes from truncating or renaming one another’s temporary files. Independent processes still submit whole snapshots.

## Observed results

| Check | Before | After |
| --- | --- | --- |
| Original formatter assertions | `flush PASS`, `restart-values FAIL`, `restart-argv FAIL`, `idempotent PASS` | All four passed. The file held all 23 keys after flush and reopening did not change its bytes. |
| Overlapping requests and reopen | The new ordered callback check lost completions and reported `cannot replace settings atomically` with `ENOENT`. | Callbacks returned `first → 100 → second → 120`. A separate reader saw `120` after immediate destruction of the writer with two saves submitted. |
| Atomic writes | Concurrent jobs reused `a4-format.toml.tmp`. | The traced run opened 27 distinct temporary files for 27 formatter writes. Eight simultaneous Rust writers each completed successfully, and the final file contained one complete snapshot. |
| Repeated original CTest | Failed on its first run in the pinned container. | 30/30 runs passed. The verbose run reported `SETTINGS-SELFTEST ok=1 checks=567 failures=0`. |

The adjacent `vedit-ui-scale-restart` and `vedit-env-import-ui` CTests passed, along with 30 settings unit tests, one settings doctest, 90 FFI library tests, and Clippy for both crates with warnings denied.

```bash
source scripts/lib-qt.sh
run_in_qt6_container ctest --test-dir target/qt6-build \
  -R '^vedit-workspace-settings-selftest$' \
  --repeat until-fail:30 --output-on-failure --no-tests=error
```
