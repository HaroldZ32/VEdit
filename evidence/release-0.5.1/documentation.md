# VEdit 0.5.1 documentation reconciliation

Reviewed on 2026-11-30 UTC from the public `v0.5.0` tag (`144acadab77cb45d1bd680beeee0108bedc21f21`) through the release preparation commit `9a46e61`, with the documentation corrections applied in the release checkout. `git log --first-parent --oneline v0.5.0..9a46e61` identifies PRs #28, #29 and #30 plus release preparation and the prior release sync. The repository has one root README and no standalone CONTRIBUTING or INSTALL files. Contributor instructions are in the README and release guide.

| Review area | Checked source and reconciliation |
| --- | --- |
| Install and build | Checked the README, user-guide appendix A, build guide, runtime packaging and native CentOS verification instructions against `scripts/ci-qt6.sh version`, `packaging/runtime/verify/verify-release-packages.sh` and `AppRun`. Confirmed all three filenames, `SHA256SUMS`, the source and package version commands, the main window title and About version source. Clarified the installed `bin/vd-app` path and `vedit-app` CLI name. Added current-guide pointers to the legacy package and acceptance pages. |
| Real-time versus project lint | Updated the user guide, capability matrix, README and diagnostics lane notes. Covered filelist-based direct child lookup, active-buffer coalescing, language-server recovery, and the manual project pass. Cross-checked the behavior against the Outline, diagnostics recovery and native workbench evidence. |
| Trace and SVN | Checked the 2,000-file limit, 32 levels and 512 rows, separate retained-AST and graph budgets, and navigation over saved files. Checked the SVN single-click selection and double-click comparison, live working buffer, sibling Project History tab, read-only revision pairs and legacy SVN bounds. Updated the README, user guide, capability matrix and release notes. [Native checks](../trace-lint-svn/verification/README.md) |
| History and links | Confirmed the edited local link targets, relevant guide headings and the pinned prior-work evidence path. The archive release notes, published evidence and third-party notices and versions were preserved. New tag and public asset destinations are checked after publication. |

The release checklist now requires this review and correction before the release PR. It records the comparison range, documentation paths, evidence and repeated checks. The docs gate is exercised by the existing `bun run verify:docs` entry point and by Qt CI. Its checks cover concrete product version references in the active install and build sections, runtime installation checks, and the current release-note introduction and download section when that note exists. Menus, workflows, known limits, external link targets and correctness of usage examples remain part of the manual review.

## Offline gate controls

The controls copied the gate, version command, Cargo manifest and relevant Markdown into temporary folders outside the checkout. Only the copies were mutated.

| Run | Observed result |
| --- | --- |
| Stale 0.5.0 package names, GitHub download URL, build-guide version, expected CLI output, and current release note | Exit 1. The gate named `README.md`, `docs/BUILD.md`, `docs/USER_GUIDE.md`, `packaging/runtime/verify/STEPS.md` and `docs/releases/0.5.1.md`, each with `references 0.5.0 (expected 0.5.1)`. |
| Restore 0.5.1 and keep the archived 0.5.0 notes, a historical example outside the installation section, and a third-party `slang-server` release link | Exit 0. `[docs] PASS: current release references match 0.5.1`. |
| Development copy with no current release-note file or README link to it | Exit 0. `[docs] PASS: current release references match 0.5.1`. |
| Candidate checkout `bash -n build/gates/docs.sh`, `bun run verify:docs`, `git diff --check` | Exit 0. The gate confirmed the required docs and matching release references. |

Fresh product and window smoke version output and the ABI checks are in the [preparation evidence](README.md). This reconciliation verifies the source checkout, local links and documentation gate. Hosted packaging and the public-download checks belong to the release workflow.
