# VEdit 0.7.0 publication verification

**Approve for publication verification. Low risk.** GitHub published stable release `v0.7.0` at `2026-12-06T18:42:13Z`. The public release and Latest API endpoints returned the same release ID, `471440669`, with `draft=false` and `prerelease=false`. The tag page and the Latest redirect both returned HTTP 200 for `v0.7.0`. [Release](https://github.com/HaroldZ32/VEdit/releases/tag/v0.7.0) · [Latest](https://github.com/HaroldZ32/VEdit/releases/latest) · [Public API](https://api.github.com/repos/HaroldZ32/VEdit/releases/tags/v0.7.0)

## Workflow and source

- `gh run watch 47682759956 --repo HaroldZ32/VEdit --exit-status --interval 45` exited 0. Attempt 1 reported success for source, Slang, Qt6, packaging, and publishing. Publishing job `146200000313` passed both the artifact transfer check and the uploaded-asset check before publication. [Actions attempt](https://github.com/HaroldZ32/VEdit/actions/runs/47682759956/attempts/1) · [Publishing job](https://github.com/HaroldZ32/VEdit/actions/runs/47682759956/job/146200000313)
- The public tag ref named annotated object `b28d1cfae3fb6e97519423cd8f937e6adfd1c6f6`. Its peeled commit, the release API target, the workflow head, and the observed default branch `main` tip were all `495a1cc3dc277815d8f7d8d0b90284a0693105d6`. The commit has two parents. The five-package contract is documented in `docs/RELEASING.md` §§5–6. [Tag object](https://api.github.com/repos/HaroldZ32/VEdit/git/tags/b28d1cfae3fb6e97519423cd8f937e6adfd1c6f6) · [Merge commit](https://github.com/HaroldZ32/VEdit/commit/495a1cc3dc277815d8f7d8d0b90284a0693105d6) · [Release procedure](https://github.com/HaroldZ32/VEdit/blob/495a1cc3dc277815d8f7d8d0b90284a0693105d6/docs/RELEASING.md)

## Downloads and launch

- Downloaded all six files through their public GitHub release URLs into the new `target/public-release-0.7.0.oi48mloF` directory in the `sync-070` worktree. The two public API asset lists agreed. Each download returned HTTP 200 and matched its listed filename, byte count, and SHA-256. The checksum file had exactly the five required package names, and `sha256sum --check --strict SHA256SUMS` reported five `OK` results and exit 0. [Observed checksum log](checksums.log) · [Public asset API](https://api.github.com/repos/HaroldZ32/VEdit/releases/471440669/assets?per_page=100)
- The public 504-byte `SHA256SUMS` matched the manifest from attempt 1 artifact `16003087097` byte for byte. Its SHA-256 is `b495df45fecc4af845f5b4401c8fff508bc48fdfb3e527630a819b601ced99f8`. The authenticated Actions ZIP matched the Actions API's byte count and SHA-256 and contained only `SHA256SUMS`. [Manifest artifact](https://github.com/HaroldZ32/VEdit/actions/runs/47682759956/artifacts/16003087097)
- The verified public `.run` executed with `--version` on Linux x86_64 using Qt offscreen and isolated temporary and XDG directories. It printed `vedit-app 0.7.0`, exited 0, and cleaned up its temporary extraction. [Public installer](https://github.com/HaroldZ32/VEdit/releases/download/v0.7.0/VEdit-0.7.0-x86_64.run)

## Default branch README

The rendered `main` README linked to Latest, the exact release, the user manual, and the 0.7.0 notes. Both documentation pages returned HTTP 200. The public release body matched `docs/releases/0.7.0.md` after normalizing line endings and trailing whitespace. The rendered README image returned HTTP 200 and matched the tag commit PNG byte for byte. It is the explicitly labeled 0.6.0 workbench capture, 1440 × 900, 188,606 bytes, SHA-256 `16080eacaffae1ae254d1ae40ad704214dd5b6d28ae2eb22a5ef19f2aa0ab87e`. [README](https://github.com/HaroldZ32/VEdit) · [Manual](https://github.com/HaroldZ32/VEdit/blob/main/docs/USER_GUIDE.md) · [Notes](https://github.com/HaroldZ32/VEdit/blob/main/docs/releases/0.7.0.md) · [PNG](https://github.com/HaroldZ32/VEdit/raw/main/docs/images/vedit-workbench.png)

## Findings and limits

No publication defects observed. The Node.js deprecation annotations were outside this verdict because GitHub ran the actions successfully on Node.js 24. Screenshot fidelity to the 0.7.0 GUI, other package launch paths, FUSE, and broader runtime compatibility were outside this check. Test acceptance used the hosted job conclusions. The independent checks covered the public files, one package version launch, and the rendered README targets. GitHub requests were read-only.
