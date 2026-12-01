# Diagnostics product-seam release check

The Qt full-suite failure on `5e709ff9cee540b3a2d0a6c190b048d88910ca13` came from the selftest's backend selection. The test specified a real Verible LSP and checked for `syntax` in the edited-line tooltip. It installed normal product diagnostics into a private profile without writing a backend choice. New profiles prefer Slang, as documented in the [user guide’s Tools section](../../docs/USER_GUIDE.md#84-工具). A real Slang server therefore revealed a mismatch in the fixture. Both servers correctly identified the missing comma and the product displayed the exact diagnostics they returned.

The original Verible-only product seam dates to `291daeb0`. The inline tooltip assertion at `a2dc125d` predates the Slang default in `4c75fe67`. `git diff --exit-code 28d4ff1 5e709ff -- src/workspace/diagnostics` reported identical diagnostics source across the prior green PR #33 and the release candidate.

## Before and after

| Run | Result |
| --- | --- |
| Complete local candidate, both servers available | CTest exit 8, 100 passed and 1 failed. The failing check was `seam.annotation-tooltip-has-syntax`. Slang reported `expected ';'` and `expected a declaration name`, plus an unrelated warning. [Full CTest](local-qa/qt-final-ctest.log) · [Slang focused log](local-qa/qt-seam-slang-default.log) |
| Independent unchanged binary replay, both pinned servers installed | Process exit 1, 20 checks, 1 failure, 0 skipped. `BACKEND-SWITCHED backend=slang` and `seam.annotation-tooltip-has-syntax FAIL`. Raw `target/release-qa/t8-diagnostics-052/before-slang-default.log`. |
| Independent reviewer’s original fallback control | Verible returned `syntax error at "b" [verible]`, 20 checks passed. The control identifies the source of the prior green result. The repair keeps the tools present. [Verible focused log](local-qa/qt-seam-verible-fallback.log) |
| Repaired focused CTest, both pinned servers installed | Exit 0, 40 checks, 0 failures, 0 skipped. Each explicitly selected backend produced the expected parser error for the fixture file and line, showed the same error inline, left disk intact, and cleared the error after the buffer was repaired. Raw `target/release-qa/t8-diagnostics-052/after-reviewed-focused.log`. |
| Standalone Verible-only and Slang-only controls | Each exited 0 with 24 checks, 0 failures and 1 explicit skip for the absent language server. The checked parser error and its inline annotation appeared and cleared even while the Outline correctly displayed a missing-tool notice. Raw `partial-verible-after.log` and `partial-slang-after.log` in the same directory. |

The test retains its original real ApplicationShell and KTextEditor entry points, asynchronous open, unsaved-buffer status, diagnostics panel, disk control and watcher-disabled reverse control. The independent reviewer found that on a partial installation the Outline gives its missing-tool notice priority over its normal analysis text. The refined test checks that exact notice for partial toolchains, while still requiring actual dirty-buffer analysis, completed verdicts and the same parser diagnostic. A standalone Verible-only replay reproduced four early fixture failures before the refinement. The independent follow-up review returned PASS with no blocking findings. A separate black-box reviewer ran the frozen focused executable with both pinned servers, using read-only mounts and networking disabled. The reviewer independently verified the executable and both language-server SHA-256 values and observed exit 0 with 40 checks, no failures and no skips. Each available LSP gets a private settings profile using the same `tools.lsp_backend` key as Preferences. The test validates the requested/effective selection after initial analysis, checks the specific error severity, file, line, producer and actual tooltip, and requires an error-free verdict both before the edit and after repairing it. An absent tool has its own explicit skip. A selected server switching to another backend fails the test. The test target, timeout and production backend behavior were preserved.

## Reproduction inputs

The pinned local Qt image was `sha256:21b17947963ee00e16e71fcdd20b4bbb051ab9ad28b988035b12262d8263790b`. Inputs were Slang 12.1.0+, slang-server 0.3.1+ (SHA-256 `134f4d0b495bb271bf701b109346ee0b28a348da4388cc408e0b85c191b66459`), and Verible `v0.0-4298-g085eef05` (SHA-256 `07bf6b456dae27815cc1d6f9952beb232a5d4b3242c5e11a417028b64e67b845`). The run mounted the frozen candidate at `/vedit-build`, used a separate writable copy of `target/qt6-build`, and bound the edited selftest and CMake file read-only. Docker networking was disabled. The environment used a private `HOME` and `XDG_RUNTIME_DIR`, `LANG=C.UTF-8` and `VEDIT_NO_ENV_AUTOCAPTURE=1`. The full gate used staged SVN and svnadmin 1.14.5, exported via `VEDIT_SVN_BIN` and `VEDIT_SVNADMIN`. An initial suite run exposed a staging problem when the product's clean host child environment removed `LD_LIBRARY_PATH`. Before CTest in the final isolated container, the staging library directory was registered under `/etc/ld.so.conf.d/` and `ldconfig -X` rebuilt that container's loader cache. Both binaries independently printed `1.14.5` without `LD_LIBRARY_PATH`. This affected only the ephemeral verification container.

```sh
# Before, in the same pinned image with both real language servers installed
QT_QPA_PLATFORM=offscreen VEDIT_QUIET=1 \
  target/qt6-build/src/app/workspace-lane-diagnostics/vedit-diagnostics-product-seam

# After
cmake --build target/qt6-build --parallel 4 --target vedit-diagnostics-product-seam
ctest --test-dir target/qt6-build -V --output-on-failure -R '^vedit-diagnostics-product-seam$'
bash scripts/build-qt-in-container.sh --tests
```

| Evidence | SHA-256 |
| --- | --- |
| Original focused executable | `ec3e2d4a32f9089f2220b5beb31359357ada4ab4d3ffed8237221fe5f686e025` |
| Repaired focused executable | `df4e9850c39ff47f8d0c372e85386bb405627959f3c2f0567fab121e0a4997c0` |
| Original replay log | `9cd91a75973d3961828fe97a56b827b346df187725b38f07fab3b2f7674404a3` |
| Repaired focused log | `e467c763e1bc6277164efb3c31b52e34d6e597ca5933204c418ae8686d9bb1c0` |
| Standalone Verible log before the review refinement | `31c20c8803d09445b81c5a251cf2d44bb57ad0b4738ec908cda873ab75e07bca` |
| Standalone Verible log after repair | `706fc177af594f739c9a12b165a90afb677ee86c43ffaff12018a4fe304fca41` |
| Standalone Slang log after repair | `cbd46c7b32da333177709d452e31c1adb24e21e079c092ebb08679946d6c16c4` |
| Scoped repair diff | `82f376991249cc94da4d982d89958f7db09700a216f7bc51f0fa76822b17e95c` |

## Full Qt gate and separate benchmark observation

The first full run of the reviewed repair returned CTest exit 8 with 100 of 101 tests passing and zero skips. The repaired diagnostics seam and all tests covering SVN passed. The unrelated `vedit-editor-open-bench` printed `OPEN-BENCH PASS checks=13 failures=0`, then aborted during exit after `QRegularExpressionPrivate::doMatch(): called on an invalid QRegularExpression object` and `corrupted size vs. prev_size while consolidating`. `vedit-editor-open-bench` was byte-identical in the pre-repair candidate and both local rebuilds, with SHA-256 `3c914a8ade8c43f506cddc500a55e4ed68a78aa575c0d7fb619ff8f767ba4005`. Ten isolated runs of the original binary each passed. The full-gate retry used the same repair, staged tools and standard gate command. It exited 0 with 101 of 101 CTests passed and zero skips. Test 33 passed in 1.01 s, test 73 in 9.96 s, and the native smoke reported `M0-SMOKE ok=1 platform=xcb`. The benchmark failure was intermittent and outside this patch's scope.

Full output is in `target/release-qa/t8-diagnostics-052/after-reviewed-full-gate-retry.log` with SHA-256 `28d38d955b6a884e44e532e48a2700e6793442e10c2e48fd9d7748398f7e0b6b`. CTest and xcb logs are under `ci-logs-reviewed-retry/qt/`. The first full-run failure is recorded as `after-reviewed-full-gate.log` with SHA-256 `4d55385c344ca6f4f79d989d11c6127aa16e2a2242cb1e592b4c1b2c2f7b80f3`. `bash build/gates/docs.sh` passed and reported matching `0.5.2` release references.

## Hosted invocation and separate packaging blocker

The exact hosted invocation on the unpatched release candidate ran `tar -xf "$RUNNER_TEMP/slang.tar"`, `tar -xf "$RUNNER_TEMP/ffi.tar"`, `bash scripts/fetch-verible.sh` and `bash scripts/ci-qt6.sh qt`. That Qt job stages the pinned Slang CLI and Verible, and the workflow does not stage slang-server for this job. `vedit-diagnostics-product-seam` passed in 6.33 s, all 101 CTests passed, and the xcb smoke reported `M0-SMOKE ok=1 platform=xcb`. The documented hosted invocation and the all-tools local invocation therefore exercise different supported backend availability. [PR #34 Qt job](https://github.com/HaroldZ32/VEdit/actions/runs/46552714550/job/142324987458) · [PR #33 prior Qt job](https://github.com/HaroldZ32/VEdit/actions/runs/46426421880/job/141877723488)

The Scala job on PR #34 attempt 1 also failed separately with HTTP 429 while fetching `org.scala-sbt:sbt:1.13.1` from Maven Central. The dependent package and CentOS job was skipped. [Scala failure](https://github.com/HaroldZ32/VEdit/actions/runs/46552714550/job/142319922724) · [Hosted certification](pr-certification.md)
