# Qt Outline status priority with Slang and no Verible

`DiagnosticsPanel::refreshFromController` now gives a partial-analysis reason for the active Slang document priority over the generic tool-discovery status. The source-only and session-failure statuses keep their existing priority. The generic tool-discovery status remains the fallback when there is no applicable document warning. The existing Qt fixture already checks the status text with the active document's symbols and diagnostics.

| Check | Observed result |
| --- | --- |
| Slang-only reproduction before the fix | `--ordered-macro-leaf-failure` exited 1 at `MACRO-UNUSED-ALIAS pass=0 catalog_chain=1` despite a live Slang session and a visible `unrelated_missing` diagnostic. The primary-failure case already showed `Source outline only` and exited 0. [Independent reproduction](../current-alias-verified.md) |
| Slang-only leaf failure, offscreen and xcb | Both runs exited 0. Tool discovery reported `missing=[verible]`. The unrelated document passed with its live issue. The active document showed `Diagnostics may be incomplete` and the Slang exit 23 reason. The panel kept the current symbols and local issues through the unsaved `1 → 0 → 1` edits. Recovery cleared the partial warning and restored the index-9 diagnostic. [Log](../../../target/outline-debug/status-priority-slang-only.log#L36) |
| Slang-only primary failure and ordered-provider control | Both exited 0. Primary failure showed `Source outline only` with Slang exit 23, no issue rows, and the current buffer's symbol after editing. The normal ordered-provider case returned five Outline rows and live diagnostics. The ordinary missing-Verible notice can appear when there is no document warning. [Log](../../../target/outline-debug/status-priority-slang-only.log#L108) |
| All three tools available | CTest exited 0 in 9.31 s with `100% tests passed, 0 tests failed out of 4`. The ordered-provider, primary-failure and leaf-failure fixtures resolved the real CLI, Slang server, and Verible language server. [Log](../../../target/outline-debug/status-priority-all-tools-retry.log#L69) |
| Both analysis tools unavailable | The toolchain UX self-test's isolated missing-tool case showed a single unavailable message naming both tools, zero Outline rows, and no fabricated issues. It reported `ok=1 checks=30 failures=0 skipped=3`. The three internal skips cover the separate local artifact-discovery scenario, which does not use the environment-provided tools. [Log](../../../target/outline-debug/status-priority-all-tools-retry.log#L17) |
| Product build and smoke | Pinned Ninja build exited 0, linking `vedit-app` and both test binaries. The rebuilt product's offscreen FFI smoke exited 0 with `FFI-ABI-SELFTEST ok=1 checks=20 failures=0`. [Build log](../../../target/outline-debug/status-priority-build.log) · [Smoke log](../../../target/outline-debug/status-priority-product.log) |
| Independent review | The Reviewer approved after rerunning both failure and recovery modes without Verible and the normal all-tools control on the same regression binary. [Review](../current-alias-verified.md) |

The first all-tools container launch exited 125 because a nested mount tried to create a directory inside the read-only checkout. The successful retry supplied the three tools through their environment paths. The checks cover the existing fixtures and the product FFI smoke. The full Qt suite and packaged releases were outside this run.

## Reproduce

Use image `sha256:eef5d09cf639998ef7d3834fc8f9d41e71f1f947be1afa2f673e14b07fca1050` with networking disabled. Start in the checkout root. Mount it read-only at `/vedit-build` and set the container working directory there. For the build, mount the existing `target/outline-debug/qt` directory writable at the same path in the container. For CTest, mount `target/outline-debug/qt/Testing` as tmpfs.

```sh
cmake --build target/outline-debug/qt --parallel 4 --target \
  vedit-app vedit-realtime-context-e2e vedit-toolchain-ux-selftest

export VEDIT_NO_ENV_AUTOCAPTURE=1
export VEDIT_SLANG=/vedit-build/target/outline-debug/bin/slang
export VEDIT_SLANG_SERVER=/vedit-build/target/outline-debug/bin/slang-server
unset VEDIT_VERIBLE_LS VEDIT_VERIBLE_LS_DIR
probe=target/outline-debug/qt/src/app/workspace-lane-diagnostics/vedit-realtime-context-e2e
QT_QPA_PLATFORM=offscreen timeout 25s "$probe" --ordered-macro-leaf-failure
QT_QPA_PLATFORM=offscreen timeout 25s "$probe" --ordered-macro-failure
QT_QPA_PLATFORM=offscreen timeout 25s "$probe" --ordered-macro-providers

export VEDIT_VERIBLE_LS=/vedit-build/target/outline-debug/bin/verible-verilog-ls
ctest --test-dir target/outline-debug/qt --no-tests=error -V \
  -R '^vedit-(realtime-ordered-macro-(providers|failure|leaf-failure)-e2e|toolchain-ux-selftest)$'
QT_QPA_PLATFORM=offscreen env -u VEDIT_SLANG -u VEDIT_SLANG_SERVER -u VEDIT_VERIBLE_LS \
  timeout 30s target/outline-debug/qt/src/app/vedit-app \
  --selfcheck-ffi crates/vd-ffi/tests/fixtures/project
```

For the xcb run, keep the Slang-only environment. Start `Xvfb -displayfd 3 -screen 0 1280x900x24 -nolisten tcp` with fd 3 redirected to a temporary file. Set `DISPLAY` to the reported display and run `QT_QPA_PLATFORM=xcb timeout 25s "$probe" --ordered-macro-leaf-failure`.

## Source and binary fingerprints

The tested source was `39a42793629225bfaf48a6aa78b4f81607117399`, which includes `ad9581e6132a927799a602704787d3904738bb4b`, plus the uncommitted patch to `src/workspace/diagnostics/diagnostics_panel.cpp`. `git diff --check` exited 0.

```text
8a8c3975670b5cb176d71bb1e40ad66893a5ff9c13d83b08664f83385c9d3440  git diff --binary -- src/workspace/diagnostics/diagnostics_panel.cpp
93dd7d627c69f524db03ffc8a2476664429799d6814911746a2eb9969a40d476  vedit-app
e89eb228b79339e2accd8d63150ed95d1189267fd97bc7e70c234029394d84cb  vedit-realtime-context-e2e
ed889f56698cd5a22843c8174bfbfb13de2ed6095384df3066e20ce9c62d9a4f  vedit-toolchain-ux-selftest
```
