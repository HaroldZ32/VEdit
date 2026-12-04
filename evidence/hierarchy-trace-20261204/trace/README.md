# Saved signal-trace acceptance

Base `d5b7d246d9384297b6cb73a912762558e8377c5f`. These results describe the first integrated trace implementation. The follow-up records bounded queries, changed-filelist failure recovery, partial compiler output, and nested filelist protection. [Repair evidence](repair/README.md)

## Lifecycle and coverage

| Case | Observed evidence |
| --- | --- |
| Release behavior | All five native trace modes passed before the change. The 4,104-file case expected a fresh elaboration on each query, and the separate real-app baseline measured no persistent trace artifact on import or restart. [Baseline](../review/baseline.log) |
| Background preparation and reuse | Import publishes actual directional graph records before the first trace action. Reopening with an explicitly failing compiler reads the saved graph and reports changed source stamps. Driver and load queries return their previous endpoints until Refresh publishes updated records. [Rust lifecycle regression](rust.log) |
| Generation isolation and failure | The old open index remains queryable with its original positions after atomic replacement. A different root cannot reuse the snapshot. A failed rebuild preserves byte-for-byte the last published snapshot, and a checksum mismatch forces reconstruction. [Rust lifecycle regression](rust.log) |
| Qt project workflow | Five native signal-trace variants passed, including the 4,104-file import, hot query after saving, refresh failure on an edit racing the worker, and explicit retry. The oversize cases exercise cancellation of a superseded Refresh and verify that its compiler exits before the replacement starts. The standard test still verifies direct jumps, directions, chain bounds, editor focus, and project switch. [First integrated Qt run](qt-first.log) |
| Plain filelist watcher | Appending to a saved `.f` marks the existing snapshot stale. The Qt expansion spy saw zero attempts and the saved file set remained in use until the Project panel Refresh adopted the new member and published its graph. The incrementally rebuilt native default selftest passed all assertions in 5.21 s. [Watcher regression](qt-watcher.log) |
| Real app | The independent reviewer exercised the normal `vedit-app` import, saved edit, restart, failed and successful Refresh, invalid-cache recovery and folder-only paths with a 194-file project under Xvfb. [Independent review](../review/README.md) |

## Timing and commands

The focused debug C ABI run used the existing two-HDL-file fixture and the pinned real Slang binary. The clock starts at enqueue and ends at the readiness poll for cold preparation, reopen, and Refresh. Hot time is the wall time of 40 sequential requests (20 driver and 20 load) submitted after readiness, including a 1 ms polling interval. Reopen here used a fresh service handle in the same test process. The independent Qt run measures real process restart separately. The sample is a functional measurement and does not establish an operating-system cold-page-cache or large-design performance threshold.

| Operation | Elapsed |
| --- | ---: |
| Cold prepare and publish | 20.45 ms |
| Reopen and verify the saved graph | 1.12 ms |
| 40 hot driver and load queries | 46.30 ms total |
| Explicit refresh and publish | 19.13 ms |

```sh
docker run --rm --network none -v "$PWD:/vedit-build" -w /vedit-build \
  -e CARGO_HOME=/vedit-build/target/cargo-home \
  -e CARGO_TARGET_DIR=/vedit-build/target/trace-rust \
  -e VEDIT_SLANG=/vedit-build/build/slang/out/slang vedit-build:local \
  bash -c 'cargo test --locked --offline -p vd-ffi --test trace_saved -- --nocapture &&
    cargo test --locked --offline -p vd-ffi --lib trace_jobs &&
    cargo test --locked --offline -p vd-deeplint --lib hierarchy::navigation'
```

The execution reported 1 C ABI, 2 worker, and 14 navigation tests passed. `cargo clippy --locked --offline -p vd-deeplint -p vd-ffi --all-targets -- -D warnings` passed using the same container inputs. `git diff --check` passed. The reviewer ran the native build and CTest from the task worktree with the shared lock and native Qt toolchain. [Rust log](rust.log) · [Clippy log](clippy.log) · [Build and CTest commands](../review/README.md)

In the independent app measurements, the 194-file candidate published its approximately 9.76 MB index 1.19–1.25 s after import dispatch. The first visible load result after preparation took 50–60 ms. The reopened load took 60 ms without another trace compiler invocation, compared with 610–680 ms and a compiler invocation on the two cited release runs. The restarted process still builds its separate module catalog. [Candidate run 1](../review/timing-candidate-1.log) · [Candidate run 2](../review/timing-candidate-2.log) · [Release run 1](../review/timing-v062-1.log) · [Release run 2](../review/timing-v062-2.log)

## Implementation scope and limits

- `crates/vd-deeplint/src/hierarchy.rs`, `hierarchy/navigation/dependencies.rs`, and `hierarchy/navigation/trace{.rs,/spool.rs,/spool/disk.rs,/spool/saved.rs}` keep the existing graph format and expose an immutable saved generation. A version header, bounded sections, and an integrity checksum reject incomplete or corrupted files. The cache is local application state, with a 4 GiB index budget and the existing 4 MiB compiler dependency manifest bound. An incomplete manifest fails preparation. Publication copies and checksums the packed bytes, and reopening streams them once to validate integrity. Both use a 64 KiB transfer buffer. A ready query uses positioned reads over indexed key ranges. Sorting can keep incoming and merged runs concurrently. During replacement, disk can also hold the current cache, the newly built spool and a staged cache. An open job keeps its immutable generation until retirement, even if another job has replaced the cache path.
- `crates/vd-ffi/src/deeplint.rs`, `deeplint/trace_jobs{.rs,/inputs.rs,/saved.rs}`, generated `include/vd_ffi.h` and `tests/trace_saved.rs` expose background preparation and validate project identity, input stamps, and generation replacement.
- `src/workspace/project/project_{model.cpp,model.h,panel.cpp}`, `src/workspace/signal_trace/signal_trace_integration.cpp`, `src/app/signal_trace_selftest.cpp`, and `docs/USER_GUIDE.md` wire explicit import and Refresh, keep folder-only mode idle, and document the saved-snapshot action. The Qt live watch has a 4,000-path ceiling. The worker validates the full retained manifest on build and reopen. A live edit beyond the watch ceiling may first be identified on reopening; action tooltips identify the saved snapshot and explicit Refresh path in the interim.
- The runtime product, FFI, and tools were exercised in the pinned Linux images. The sandbox denied the Rust nightly/Miri installation path; the Rust/C ABI checks ran natively. A crash during OS-level rename durability, network filesystems, and non-Linux builds were outside the observed test set.
