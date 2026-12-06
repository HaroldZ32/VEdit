# VEdit 0.7.0 metadata review

**PASS for the T7 metadata scope.** Verification ran in `.mpd/worktrees/metadata-070` against the edited working tree at base `8dbaf9ac30e5a1b1e92ef1d03776cfa84677dbd6`. The 11 candidate file hashes before and after the gates agree in [candidate-gates.log](candidate-gates.log).

| Check | Result | Evidence |
| --- | --- | --- |
| Candidate version and docs gate | `bash scripts/ci-qt6.sh version` returned `0.7.0` and exit 0. `bash build/gates/docs.sh` passed both checks and exited 0. | [candidate-gates.log](candidate-gates.log) |
| Workspace metadata | `cargo +stable metadata --locked --offline --no-deps --format-version 1` reported all 11 packages at `0.7.0`. The CMake declarations, Qt application version, crate inventory and Cargo lock agree. A parsed lockfile comparison found only the 11 workspace version changes and identical records for the 206 third-party entries. | [versions-and-links.log](versions-and-links.log) |
| Version links | The README, user guide and notes use `/releases/tag/v0.7.0`. The README points to `docs/releases/0.7.0.md` in this checkout. The five tag-scoped source links use `v0.7.0` and their target paths exist in the candidate and its base. | [versions-and-links.log](versions-and-links.log) |
| Hosted asset contract | The five literal package names in the release notes match all five names returned by `bash scripts/ci-qt6.sh release-assets` plus `SHA256SUMS`. Synthetic positive case exited 0 and a sixth package was rejected with exit 1. The release workflow uses that command's list for draft upload and reads `docs/releases/$VERSION.md` for notes. | [hosted-asset-contract.log](hosted-asset-contract.log), [release workflow](../../../.github/workflows/release.yml) |
| Change summary | The first-parent range `v0.6.3..8dbaf9a` contains PR #54 (previous release sync), #55 (Slang diagnostics retention and the 10,000-file trace advisory), and #56 (plugin protocol, package manager, SDK and template, native plugin and provider retirement). Those substantive changes appear in the candidate notes. `git diff --check` exited 0. | [history.log](history.log), [candidate notes](../../../docs/releases/0.7.0.md) |

The local asset test used synthetic bytes. This review covers filenames and expected tag paths. It leaves actual archive contents, binaries and public URLs for build and publication verification. The notes' build/CI behavior describes the separate parallel-build change and needs its own review on the integrated candidate. The README screenshot identifies its capture as 0.6.0. Checking current screenshots against the running 0.7.0 application is part of the release runbook.

Non-blocking wording in the build section of the notes: `不再固定为固定值` repeats the same idea.
