# Independent build review

**FAIL · T3 · `73042f63d2231f06f0c7114b26757a3d07197b0f`**. All candidate checks ran in `.mpd/worktrees/parallel-070`. The recorded verdict is `rec-20261206T162356-959a13`. It opened repair `rep-20261206T162356-0e53b1`.

## Blocking findings

1. The automatic job selector chose three CMake jobs with 2 GiB left in a 10 GiB cgroup. With a 1 GiB reserve and 3 GiB per job, the documented calculation should use the one-job minimum. This was reproduced against the candidate with synthetic `/proc` and cgroup files. A low-usage case also selected three jobs. [Resource boundary output](memory-headroom.log)
2. The local Rust gate's pinned image recipe still uses `ninja -C build` and `ninja -C build install` for GtkSourceView. The emitted cold-stage recipe has no explicit job bound or serial verbose diagnostic replay. BuildKit used the cached layer on this run. [Image step emitted by the local gate](local-rust-gates.log#L45)

## Checks

| Check | Observed result |
| --- | --- |
| `bash scripts/ci/check-build-jobs.sh` | Exit 0. A compiled CMake fixture selected four jobs and reached four concurrent compiler processes. The CPU-quota fixture selected two and the memory-cap fixture selected one. A failing first pass replayed once at one verbose job and still returned 2 after successful diagnostic compilation. A permanent failure also returned 2. Cargo and Make command doubles confirmed replay flags and exit propagation. [Log](build-jobs.log) |
| `VEDIT_CI_LOG_DIR=target/ci-review-logs VEDIT_QT6_BUILD_IMAGE_REF=vedit-qt6-build:parallel-070 bash scripts/ci-qt6.sh qt-build` | Exit 0. The hosted entry did 94 incremental Ninja steps at four jobs without a diagnostic replay. The two pinned Qt smoke tests passed. The first smoke test invocation used the host UID and could not write CTest's log. Running as the image's default user resolved the permission error. [Build](hosted-qt.log), [smoke tests](qt-smoke.log) |
| Same Qt entry with `VEDIT_QT6_BUILD_JOBS=2` and a read-only Docker overlay over one test translation unit | The real compiler failed on the injected `#error`. The launcher emitted one `ninja -v -j 1` replay and returned the original exit 1. The overlay left the tracked source untouched. [Log](hosted-qt-failure.log) |
| `VEDIT_CI_LOG_DIR=target/ci-review-logs bash scripts/ci-qt6.sh rust-gates` | Exit 0, eight Cargo jobs on the warm build. An explicit `VEDIT_BUILD_JOBS=0` was refused with exit 2. [Success](hosted-rust-gates.log), [invalid setting](hosted-rust-invalid-jobs.log) |
| `bash scripts/gates.sh` | Eight Cargo jobs for Clippy and seven for test compilation. Cargo reported 65 test executables before executing the suite. The run reached test execution once and exited 1 with 31 failures in `vd-deeplint`, including 30 that reported missing Slang. The separate prerequisite build was stopped after the release-blocking findings were recorded. Full Rust runtime results remain open. [Local gate](local-rust-gates.log), [partial prerequisite build](slang-prerequisite.log) |
| `bash build/gates/docs.sh` | Exit 0 in the candidate worktree. Source whitespace check exited 0. The whole-commit whitespace check reported an extra final blank line in the writer's `evidence/parallel-build-070/pinned-rust.log`. MPD's separate `docs` gate resolved the main workspace, so it provides no worktree verification. [Candidate checks](candidate-docs.log) |
