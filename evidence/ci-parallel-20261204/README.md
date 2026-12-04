# Qt6 CI scheduling and timing

## Hosted baseline

GitHub job and step timestamps are in [hosted-steps.tsv](hosted-steps.tsv). The two successful dev runs skipped packaging and restored the pinned slang binary. Qt image preparation is timed from the Qt step start to CMake configure. The C++ interval starts at the CMake build marker and ends at the first post-build check. CTest reports its own wall time.

| Run | Workflow elapsed | Rust step | Qt image, configure reached | C++ build | CTest | Qt step overall |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [47238275472](https://github.com/HaroldZ32/VEdit/actions/runs/47238275472) | 29m50s | 3m40s | 1m45s | 6m42s | 6m19s, 107 tests | 14m51s |
| [47273280664](https://github.com/HaroldZ32/VEdit/actions/runs/47273280664) | 23m05s | 3m49s | 2m17s | 9m10s | 6m46s, 107 tests | 18m18s |

The 29m50s run also spent roughly 10 minutes outside active job steps, including delayed GitHub job completion reporting. The previous PR #52 run failed after 51m01s because the former Ubuntu mirror list returned HTTP 502/503 during image preparation. Its wall time is recorded separately from successful baselines. [PR run 47294046228](https://github.com/HaroldZ32/VEdit/actions/runs/47294046228)

For packaging-enabled comparison, release run 47248917618 took 62m59s with a 7m36s slang cache miss, 3m45s Rust, a 14m50s Qt build/test step, 40s F2 preparation, a 17m58s gap before the package job started, and 14m50s for its package job. Compare package job time and runner/dispatch gaps independently of PR validation. [Release run 47248917618](https://github.com/HaroldZ32/VEdit/actions/runs/47248917618)

## Scheduling changes

- The slang job keeps its existing recipe cache and SHA-256 check. The Qt6 build and gates job prepares its Qt image alongside Verible staging and the Rust build and checks on one `ubuntu-24.04` runner. It waits for both results and links the real Rust library after its existing tests, C ABI, formatting and clippy gates. The Rust archive and generated header stay on that runner, with their SHA-256 values logged.
- The same CMake/Ninja build still runs once, at three compile jobs. The selected CTest names `vedit-project-lint-e2e` and `vedit-workspace-vcs-selftest` run serially in a second container during the regular serial CTest stream. The separate container reads the same checkout and build outputs, with private `/tmp`, loopback, CTest state and exact XDG runtime mounts. The original test registrations, including executable paths, arguments, timeouts and environments, drive both streams.
- The Qt gate waits for both CTest exits. The regular stream checks the Xvfb smoke, then translation, documentation and compiled version gates must also pass. F2 input collection, package assembly, all three format checks, CentOS 7 checks and release publication still follow the existing workflow gates.
- Historical timings put the projected active-step savings near 4–5 minutes on a comparable warm run. Qt image preparation contributes up to 1m45s–2m17s of overlap and the selected CTests contribute about 3 minutes. C++ compilation remains the dominant sequential work. This estimate excludes runner dispatch, APT/network variance and resource contention.

## Local verification

The scheduled test step ran against the existing PR #52 Qt binaries in `vedit-qt6-build:local`, with hash-verified Slang CLI and Verible. The original inventory and the combined shard inventory matched exactly at 110 names. The isolated stream passed both tests in 185.83 seconds. The regular stream ran 108 cases in 234.24 seconds, with 99 passes, eight skips and one failure. The scheduled command returned failure after 235.69 seconds. The failing case started after 202.96 seconds of regular cases, after the isolated stream completed. Adding both CTest durations gives 420.07 seconds of test work at the observed case speeds. That sum is a comparison estimate rather than a second full serial measurement. [Inventory](local-inventory.txt) · [Scheduled run](local-parallel.log)

The unchanged single-container serial invocation independently reproduced the same `vedit-module-closure-e2e` assertion in 20.66 seconds. With SlangServer absent, the product fell back to Verible and did not publish the Slang project-catalog waiting state expected by the test. The same serial test passed in 11.19 seconds when given the installed, hash-checked SlangServer via `VEDIT_SLANG_SERVER`. The failed gate still blocks downstream steps. [Serial control](local-module-closure-serial.log) · [SlangServer control](local-module-closure-with-server.log)

The application and smoke executable SHA-256 values matched before and after testing. Standalone Xvfb smoke reported `M0-SMOKE ok=1 platform=xcb` with llvmpipe. Translation, documentation and CLI version gates passed in separate invocations after the blocking CTest failure. Missing builder tags also produced nonzero preparation results for both branches. [Hashes](local-after.sha256) · [Xvfb](local-xcb.log) · [Other gates](local-followup-gates.log) · [Preparation failure control](local-prepare-failure.log)

## Hosted comparison

After the review commit reaches PR #52, record its `headSha`, event, attempt and exact SHA used by checkout. Use `gh run view RUN_ID --json jobs,createdAt,updatedAt,conclusion,headSha,event` for wall time and per-step intervals. Compare only successful, standard `ubuntu-24.04` runs with matching package mode and slang cache state. Use the elapsed times for Rust/image preparation, `Build Qt6 product` and the `Run CTest` step, both CTest counts and outputs, plus the timestamps for the overlapped image/Rust branches. Report PR elapsed and step elapsed separately so runner and service queues are visible. For a packaging-enabled run, record downloaded asset names and hashes, the unchanged built-to-packaged `cmp` checks, CentOS 7 results, and any queue gap between Qt and packaging. Track hash equality across the workflow’s artifact boundaries. Historical commits and different accepted system package revisions can produce different hashes.
