# T12 repair: conservative reclaimable cache and portable CPU fixtures

Worktree `.mpd/worktrees/parallel-070`, base `cd1f9ab` (changes uncommitted; no git writes).
Inputs: T10 architecture FAIL and T11 independent retest FAIL
(`rec-20261206T164528-dd7778`), both accepted by the Lead:

- `vedit_default_jobs` credited the whole `file` / `total_cache` count as
  reclaimable, including tmpfs/shmem pages that cannot be reclaimed without
  swap. A swap-disabled 1.5 GiB cgroup with a 416 MiB tmpfs therefore selected
  7 jobs where 1 fit, and a 3 GiB/CMake-job ancestor fixture selected 2 where 1
  fit.
- Both cache fixtures hard-coded 2 jobs, so a one-CPU host could not pass the
  regression.

## Changes (only the two files in the T12 write scope)

| File | Change |
| --- | --- |
| `scripts/lib-build-jobs.sh` | Reclaimable credit is now `max(0, inactive_file - shmem)` for v2 and `max(0, total_inactive_file - total_shmem)` for v1. Active file pages and tmpfs/shmem are never credited; `file`/`total_cache` is no longer used as a fallback. No inactive field → zero deduction. Usage is clamped so the credit can never go below zero. |
| `scripts/ci/check-build-jobs.sh` | Memory fixtures rewritten: conservative inactive-only credit; shmem/tmpfs exclusion; zero credit when the inactive field is absent; a deterministic swap-disabled tmpfs reproducer (1.5 GiB cap, 416 MiB tmpfs, 64 MiB/job); the reviewer ancestor reproducer (10 GiB cap, 8 GiB current, 7 GiB shmem, 3 GiB/CMake job); v1 equivalents (`total_inactive_file`, `total_shmem`); sentinel and clamp cases. Cache expectations are computed from `nproc` (`min(nproc, 2)`), so the full regression passes on one CPU. |

Core policy is unchanged: overrides still win, invalid overrides still fail with
exit 2, a failed compile is replayed once with one verbose job and the original
failure survives, and tests run at most once.

## Checks (logs in this directory)

| Check | Observed result | Log |
| --- | --- | --- |
| `bash scripts/ci/check-build-jobs.sh` (host) | PASS. New fixtures print `swap-disabled tmpfs (7 before the conservative fix)` and `ancestor cap with 7 GiB unswappable shmem (2 before the conservative fix)`; Docker context positive/negative probes PASS. | `check-build-jobs-host.log` |
| Same regression pinned to one CPU (`taskset -c 0`) | PASS; `nproc=1`, `cpu-quota-limited=1`; all expectations, including the rewritten cache cases, hold on one CPU. | `check-build-jobs-onecpu-host.log` |
| Same regression in `vedit-qt6-build:parallel-070` (real Ninja) | PASS; auto jobs=8, measured 8 concurrent compilers; fail-once replay and permanent-failure policy unchanged. | `check-build-jobs-qt6-container.log` |
| Same regression in a one-CPU container (`--cpus=1`) | PASS; auto Ninja jobs=1, measured 1 compiler; `cpu-quota-limited=1`. Docker warns that cpuset is unsupported here, and `--cpus=1` reports `nproc=1`, so this is the usable one-CPU container mode. | `check-build-jobs-onecpu-container.log` |
| T11 swap-disabled tmpfs reproducer (real container: `--cpus=8 --memory=1536m --memory-swap=1536m --tmpfs /scratch:rw,size=448m`, 416 MiB written, 64 MiB/job) | `memory.max=1610612736`, `memory.swap.max=0`, `memory.current=441774080`, `file 436314112`, `shmem 436207616`, `inactive_file 0`. Old helper at `cd1f9ab`: **7** jobs. Fixed helper: **1** job (before the tmpfs fill: 7, the control). | `tmpfs-reviewer-reproducer.log` |
| T11 ancestor reproducer (10 GiB cap, 8 GiB current, 7 GiB shmem, 3 GiB/CMake job) | Old helper at `cd1f9ab`: **2**. Fixed helper: **1**. The 600 MiB low-usage control still selects 2 on 8 CPUs. | `headroom-reviewer-reproducer.log` |
| Cold Rust/GtkSourceView image rebuilt from the final tree (`VEDIT_BUILD_IMAGE_REF=vedit-build:t12-cache VEDIT_QT6_BUILD_JOBS=2`) | PASS; both GtkSourceView steps log `[compile] ninja jobs=2`; image `sha256:ee82bfb6e302efd5ddca0f07137d024f5c99cb01fcd95ab0319ccf19a6f4c205`; `/opt/vedit/lib-build-jobs.sh` sha256 `d5afb815…4e13ff` equals the worktree helper; GtkSourceView 4.6.1. | `cold-rust-image-build.log`, `cold-rust-image-console.log`, `final-state.log` |
| `bash -n` on both changed scripts; `git diff --check` | clean. Only the two scripts are modified; evidence is untracked. | `final-state.log` |

## Limits / not claimed

- The host is cgroup v2 only. v1 (`total_inactive_file`, `total_shmem`,
  `total_cache`, unlimited sentinel) is covered by synthetic fixtures, not a v1
  host.
- The real tmpfs container verifies the reviewer's scenario on cgroup v2; its
  exact `inactive_file`/`shmem` values depend on the kernel and are recorded in
  the log above.
- No hosted GitHub CI run was made in this task; the focused regression, the real
  Ninja path, the one-CPU runs and the cold image rebuild are the local evidence.
- No product metadata was edited. T10/T11 rechecks remain separate tasks.
