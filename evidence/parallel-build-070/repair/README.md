# T9 repair: cold GtkSourceView build and constrained memory

Worktree `.mpd/worktrees/parallel-070`, base `73042f6` (change uncommitted; no git writes by this seat).
Inputs: T5 architecture FAIL and T3 independent review FAIL
(`rec-20261206T162356-959a13`). T9 addresses the two blocking findings:

1. the cold hosted `prepare-qt` path compiled GtkSourceView with raw
   `ninja -C build` / `ninja -C build install` from
   `scripts/docker/Dockerfile.build` (via `scripts/build-qt.sh` →
   `scripts/lib.sh::build_build_image`), bypassing the shared job policy and the
   single verbose serial replay;
2. `vedit_default_jobs` used the cgroup limit only and ignored finite remaining
   memory (`memory.current` / `memory.usage_in_bytes`).

## Changes (all under the T9 write scope)

| File | Change |
| --- | --- |
| `scripts/docker/Dockerfile.build` | rust-build stage copies `scripts/lib-build-jobs.sh` and runs the pinned GtkSourceView build/install through `vedit_ninja_build`; declares `VEDIT_BUILD_JOBS` / `VEDIT_QT6_BUILD_JOBS`; COPY paths are repository-relative |
| `.dockerignore` (new) | repository-root context allowlist: only `scripts/lib-build-jobs.sh`, `scripts/docker/Dockerfile.build`, `scripts/docker/vault.repo.in` |
| `scripts/lib.sh` | `build_build_image` forwards both job overrides as `--build-arg` and passes the repository root as the build context |
| `scripts/lib-qt.sh` | Qt6 image build uses the same repository-root context |
| `scripts/lib-build-jobs.sh` | v2/v1 remaining-memory accounting with ancestor walk, reclaimable file cache (`file` / `total_cache`), `max`/sentinel handling and limit-only fallbacks; new `vedit_run_ninja` / `vedit_ninja_build` (1.5 GiB per job) using the same `vedit_compile_retry` policy |
| `scripts/ci/check-build-jobs.sh` | regression cases for v1/v2 remaining memory, ancestor limit, sentinel, clamp, a real Ninja success/fail-once/permanent fixture, Ninja argv/echo checks, fake-Docker override/context checks, and Docker context positive/negative probes |

Core policy is unchanged: an empty override auto-sizes from resources, an
invalid/non-positive override fails with exit 2, a failed compile is replayed
exactly once with one verbose job, the original failure status is returned even
when the diagnostic replay succeeds, and tests execute at most once. The existing
CMake/Cargo/Make assertions were not weakened.

## Checks (logs in this directory)

| Check | Observed result | Log |
| --- | --- | --- |
| `bash scripts/ci/check-build-jobs.sh` (host) | PASS; CMake/Cargo/Make policy unchanged; Docker context positive + negative probes PASS. Real Ninja fixture SKIP on this host (no ninja; the hosted runner and images have it). | `check-build-jobs-host.log` |
| Same regression inside `vedit-qt6-build:parallel-070` | PASS with real Ninja 1.13.2: auto jobs=8, measured 8 concurrent compiler processes; fail-once replayed once with `-j 1 -v`, diagnostic exit 0, original exit 37 returned; permanent failure returned 37 with one replay; invalid `VEDIT_QT6_BUILD_JOBS=0` refused with exit 2. | `check-build-jobs-qt6-container.log` |
| Reviewer memory reproducer (`memory-headroom-fixture`, 10 GiB limit, 8 GiB current, 32 GiB MemAvailable, 8 CPU) | old helper at `73042f6` selects **3**; fixed helper selects **1** (2 GiB minus 1 GiB reserve cannot fund a 3 GiB job). | `reviewer-headroom-recheck.log` |
| Live cgroup v2 (`cgroup2fs` host) | `--memory=8g --cpus=4` → jobs=4 (memory-bound, memory.current and `file` read); `--memory=2g --cpus=1` → jobs=1; `--memory=4g --cpus=2` → jobs=1 (1 GiB reserve leaves <2 jobs). | `cgroup-live.log` |
| Cold Rust/GtkSourceView image build `VEDIT_BUILD_IMAGE_REF=vedit-build:t9-cold VEDIT_QT6_BUILD_JOBS=2` | PASS. Emitted layer copies `/opt/vedit/lib-build-jobs.sh`, and both GtkSourceView ninja steps log `[compile] ninja jobs=2` (forwarded override reached Docker); GtkSourceView 4.6.1 installed. | `cold-rust-image-build.log`, `cold-rust-image-console.log`, `cold-image-key-lines.log` |
| Built image content | `image_id=sha256:9dd31a1d1b3a230873fbcd4a90bffd39b63b877f8a172e5f2bcc6a2342a43297`; `/opt/vedit/lib-build-jobs.sh` sha256 `d2ec2694…d02588` equals the worktree helper; `pkg-config --modversion gtksourceview-4` = `4.6.1`. | `cold-image-key-lines.log` |
| `bash -n` on the four changed shell scripts; `git diff --check` | clean | `change-scope-and-syntax.log` |

Build context evidence: the positive probe copies exactly the three allowlisted
files (`FROM scratch`), and the negative probe proves `README.md` is not in the
context. Both are part of `check-build-jobs.sh`, so a future allowlist drift fails
the regression.

## Not validated / limits

- The full cold **Qt6 (Ubuntu) image** was not rebuilt (heavy apt layer); its
  context/args wiring is covered by the fake-Docker assertions and the real
  context probe, and it copies only the recipe the probe includes.
- The live host cgroup is v2 only. v1 handling (`memory.limit_in_bytes`,
  `memory.usage_in_bytes`, `total_cache`, unlimited sentinel) is covered by the
  synthetic fixtures in `check-build-jobs.sh`, not by a v1 host.
- The cold image build proves the success path and override forwarding in real
  Docker. The failure/replay path is proven by the real Ninja fixture inside the
  image, not by injecting a failure into the multi-minute cold build.
- No product metadata was edited. No git writes; the worktree changes are left
  for the captain.

## Review status at completion

T5 and T3 are completed (both FAIL on `73042f6`); their two blocking findings are
the ones repaired above. T10 (architecture recheck) and T11 (independent retest)
are still pending. No newer reviewer finding was delivered to this seat while T9
ran.
