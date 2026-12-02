# VEdit 0.5.2 release evidence

## Published release

VEdit 0.5.2 was published from `80e268caa8054aa04c1c242225f338ab30d8c8f6`. All seven tag workflow jobs passed. An independent download of the three public packages and `SHA256SUMS` matched the byte counts and SHA-256 digests from the tag build. [Public download verification](publication.md) · [Successful release PR](pr-success.md) · [Local package checks](local-qa/README.md) · [Local 101-test Qt run with both language servers](diagnostics-backend.md)

## Candidate baseline

On 2026-12-01 (Asia/Shanghai), `release/0.5.2` started at `80736929a7666a474d72de8263d502705f1af438`. The worktree was clean before release preparation. The previous release, `v0.5.1`, resolves locally to `21e3503621bbd417c77b3a9dcfdbbfbd6d0f12ed`. The [public release page](https://github.com/HaroldZ32/VEdit/releases/tag/v0.5.1) is documented in the [0.5.1 publication record](../release-0.5.1/publication.md).

| Local check | Observed result |
| --- | --- |
| `git --no-optional-locks status --short --branch` | `## release/0.5.2` |
| `git rev-parse HEAD 'refs/tags/v0.5.1^{commit}'` | Candidate baseline `80736929a7666a474d72de8263d502705f1af438`, previous release `21e3503621bbd417c77b3a9dcfdbbfbd6d0f12ed` |
| `git log --first-parent --oneline v0.5.1..80736929a7666a474d72de8263d502705f1af438` | `8073692` merges PR [#33](https://github.com/HaroldZ32/VEdit/pull/33). `f41a544` merges PR [#32](https://github.com/HaroldZ32/VEdit/pull/32), which synced `v0.5.1` back to `dev`. |
| `git diff --shortstat v0.5.1 80736929a7666a474d72de8263d502705f1af438` | 223 files changed, 22,448 insertions, 355 deletions |

## Acceptance criteria

[Release guide §6](../../docs/RELEASING.md#6-github-actions-验证与发布qt-产品线) requires evidence for each stage.

1. Audit the current docs and screenshots against the release candidate. Verify the CLI and About versions, package names, links, commands and screenshot provenance.
2. Pass `bash build/gates/qt6-cxx.sh`, `bash scripts/gates.sh`, `bash build/gates/lrelease.sh` and `bash build/gates/docs.sh`. The translation catalogue must have zero unfinished or untranslated messages.
3. Build all three Linux x86_64 packages with `bash packaging/runtime/build.sh` and run `sha256sum --check --strict SHA256SUMS`. Verify the F2 isolation controls, CentOS 7 userspace, AppImage extraction, FUSE-free tarball and `.run` launches, packaged version and tools, launch without host Git or SVN, and propagation of a failing test program's exit status.
4. Pass the `main` PR's Actions checks, including packing and verifying the merge-test commit. Merge with a merge commit, push the matching annotated `v0.5.2` tag, and verify tag-triggered publication.
5. Confirm the public release contains the three packages and `SHA256SUMS`. Record asset sizes and verify public asset hashes. Inspect the rendered homepage, guide, notes and screenshots, then submit the `main` to `dev` sync PR.

## Preparation evidence

- [Documentation review and screenshot inventory](documentation.md)
- [Version, docs gate and link check output](preparation.log)
