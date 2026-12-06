# VEdit 0.7.0 release metadata evidence

Task T4 (release metadata + docs audit). Worktree `.mpd/worktrees/metadata-070`.

- Baseline published tag: `v0.6.3`
- Candidate commit: `8dbaf9ac30e5a1b1e92ef1d03776cfa84677dbd6` (merge of PR #56)
- Metadata changes are left **uncommitted** in this worktree; the captain commits
  and integrates them into the release branch. This seat performed no git writes.
- T1 (release-explorer) mapped the version-bearing files: `CMakeLists.txt`,
  `Cargo.toml`/`Cargo.lock` (workspace crates only), `src/terminal/CMakeLists.txt`,
  `README.md`, `docs/USER_GUIDE.md`, `packaging/runtime/verify/STEPS.md`.
  `docs/releases/0.7.0.md` did not exist. T1 verified the public baseline `v0.6.3`.

## Changes prepared

| Path | Change |
| --- | --- |
| `CMakeLists.txt` | `project(VEdit VERSION 0.7.0)` |
| `src/terminal/CMakeLists.txt` | `project(VEditTerminal VERSION 0.7.0)` |
| `Cargo.toml` | workspace package version `0.7.0` |
| `Cargo.lock` | the 11 `vd-*` workspace packages bumped to `0.7.0`; third-party entries untouched |
| `src/app/main.cpp` | `QCoreApplication::setApplicationVersion("0.7.0")` (used by `--version` and About) |
| `docs/rust-crates.txt` | the 11 `vd-*` inventory rows bumped to `0.7.0` |
| `README.md` | release tag/asset examples/notes link `0.7.0` |
| `docs/USER_GUIDE.md` | appendix A download tag and asset examples `0.7.0` |
| `docs/BUILD.md` | version statement and `--version` example `0.7.0` |
| `packaging/runtime/verify/STEPS.md` | CentOS 7 verification commands and expected `vedit-app 0.7.0` |
| `docs/releases/0.7.0.md` | new release notes: plugin protocol/packages/SDK+template, #55 outline+filelist fixes, build/CI job selection, downloads table, known limitations |

`Cargo.lock` was edited in lockstep with `Cargo.toml` because the pinned Rust
1.99.0 toolchain on this host has no `cargo` component; the lock was then
accepted by `cargo +stable metadata --locked --no-deps` (see `version.log`).

## Product vs SDK version decision

- Product, Cargo workspace and SDK/template archive versions are all `0.7.0`.
  `scripts/package-plugin-sdk.sh <version> <dir>` takes the version as an
  argument and `scripts/ci-qt6.sh author-assets` passes
  `$(bash scripts/ci-qt6.sh version)`, so the two extra archives are
  `vedit-plugin-sdk-0.7.0-…` and `vedit-plugin-template-0.7.0-…`.
- The plugin wire protocol stays **v1** (`protocol/v1.json`, manifest
  **schema 2**, runtime `vedit-linux-x86_64-v1`). The protocol is not renamed or
  bumped by the product release.
- `package.json` stays `0.0.0`: it is verification orchestration only and is
  never a product version (see its own description and AGENT.md §4).
- Historical values were not rewritten: `docs/releases/0.6.3.md`, the
  third-party `toml_datetime 0.6.3` rows, `build/gui-spike/app/Cargo.lock`, the
  RPM baseline and prior evidence logs keep their original versions.

## Checks run (reproducible logs in this directory)

| Check | Observed result | Log |
| --- | --- | --- |
| `bash scripts/ci-qt6.sh version` | `0.7.0` | `version.log` |
| `cargo +stable metadata --locked --no-deps --format-version 1` | lock accepted; all 11 workspace packages report `0.7.0` | `version.log` |
| `python3 evidence/release-0.7.0/check-version-consistency.py` | 26 PASS, 0 FAIL (build files, lock, app string, docs, notes; no unexpected live `0.6.3`) | `version-consistency.log` |
| `bash build/gates/docs.sh` | `[docs] PASS` — required docs and current release references match `0.7.0` | `docs-gate.log` |
| `python3 evidence/release-0.7.0/check-links.py` | 8 release-facing files checked; 0 broken relative links/anchors | `link-audit.log` |
| `git diff --check` | clean | `worktree-status.log` |
| `git status --short` / `git diff --stat` | 10 tracked files changed (54+/54−), 2 new paths; no commits | `worktree-status.log` |

## Docs audit per RELEASING §6.2

- `README.md`: download section, tag, asset names and release-notes link now
  `0.7.0`; the `开发插件` section added by #56 (SDK + independent template)
  matches the current release assets and `docs/PLUGIN_DEVELOPMENT.md`.
- `docs/USER_GUIDE.md`: appendix A tag/assets updated; A.3 plugin install
  commands match `PLUGIN_PACKAGE.md` and the `--vepk` CLI.
- `docs/BUILD.md`: version statement, `--version` example, §7 five-asset
  packaging and CI description match `scripts/ci-qt6.sh`
  (`core_package_names` + `sdk_package_names`, five packages + `SHA256SUMS`).
- `docs/capability-matrix.md` and `THIRD_PARTY_NOTICES.md`: no release-version
  references; #56 already removed the retired Scala/HDL provider rows and
  notices, so nothing needed editing here.
- `AGENT.md` (worktree baseline): audited; contains no version pins, and its
  packaging paragraph already matches the five-asset release (SDK + template).
- `docs/RELEASING.md`: no hardcoded version; §5 asset table and §6 checklist
  already describe the five-package + `SHA256SUMS` release.
- No `CONTRIBUTING*` file exists in this repository, so there is no separate
  contribution guide to update.
- `packaging/runtime/verify/STEPS.md`: CentOS 7 commands and expected
  `vedit-app 0.7.0` updated.
- Release-notes external links use the `v0.7.0` tag/blob paths. They are
  **pre-publication targets**; per RELEASING §6.3 they are checked again after
  the tag and GitHub draft exist. All referenced paths (`docs/PLUGIN_*.md`,
  `protocol/v1.json`, `docs/USER_GUIDE.md`) exist at the candidate commit.

## Not performed / not claimed

- No candidate build was produced in this metadata task: product
  `--version`, About, package filenames/`SHA256SUMS`, AppImage/tar.gz/.run
  startup, CentOS 7 checks and the five-asset packaging are **not** claimed
  here. They belong to the release build/QA lane and must be recorded under
  `evidence/release-0.7.0/` from that build (or a new batch directory).
- Screenshots were not re-captured. `docs/images/vedit-workbench.png` is
  unchanged since `v0.6.3` and its README caption intentionally says
  `VEdit 0.6.0` (a historical capture); no 0.7.0 screenshot fidelity is
  claimed. RELEASING §6.4 still requires a candidate-GUI comparison.
- CI-optimization claims describe the requested `chore/parallel-build-070`
  change (agent-1, uncommitted in `.mpd/worktrees/parallel-070` at audit time;
  no PR id yet). Agent-1 confirmed the four factual claims: CPU/memory-based
  default job counts, `VEDIT_BUILD_JOBS`/`VEDIT_QT6_BUILD_JOBS`/
  `CMAKE_BUILD_PARALLEL_LEVEL`/`CARGO_BUILD_JOBS` overrides, one single-job
  verbose replay after a failure, and the original failure still failing the
  build; tests run separately and at most once. The bullet must be re-checked
  when that change is merged, and a PR link can be added then.
- No published CI results or timings are claimed for the optimization.

## Status

Metadata is ready for captain integration into the release branch. Open items
for the release lane: candidate build/package checks, screenshot comparison,
post-tag link verification, and the CI-optimization commit/PR reference.
