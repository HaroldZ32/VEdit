# VEdit 0.6.0 release evidence

## Source baseline

`release/0.6.0` started from `e6a0f00e14ef2233efedbbe158d03146dcdcca5c` with a clean release worktree. The previous stable release, `v0.5.2`, resolves to `80e268caa8054aa04c1c242225f338ab30d8c8f6`. GitHub returned the public release and the merged PRs below. PR #35 synced `v0.5.2` back into `dev`. The release version metadata was updated in `11bfd39693e8b56c12d7114ca0bfaa430cbb8fd9`. [Previous publication](../release-0.5.2/publication.md) · [Preparation transcript](preparation.log)

| PR | Merge commit | Changes included |
| --- | --- | --- |
| [#36](https://github.com/HaroldZ32/VEdit/pull/36) | `c078c2b89ffe7c8a3c33572ac990e5114564220b` | Preserve direct HDL dependencies in realtime analysis during incomplete edits and preprocessing. [PR evidence](../outline-unknown-module-closure/README.md) |
| [#37](https://github.com/HaroldZ32/VEdit/pull/37) | `504798b06b459241214eb4653f5f32915c1ccac4` | Add `-v` library file and `-y` library directory resolution and reduce dock minimum sizes. [PR evidence](../filelist-vy-and-dock-sizing/README.md) |
| [#38](https://github.com/HaroldZ32/VEdit/pull/38) | `55fb05c55cde95b84cf18dedd47a05f429b153b3` | Poll SVN status and revision for large working copies without registering filesystem watches. [PR evidence](../svn-watch-budget/public/README.md) |
| [#39](https://github.com/HaroldZ32/VEdit/pull/39) | `6a729a5b096b5494f2683db19ecb0a33cd35cc78` | Preserve fixed-pitch columns, wrap preferences and the live source view font when splitting. [PR evidence](../editor-column-alignment/README.md) |
| [#40](https://github.com/HaroldZ32/VEdit/pull/40) | `e6a0f00e14ef2233efedbbe158d03146dcdcca5c` | Elaborated instance paths and navigation, source jump highlights, project tabs, code fonts, file operations, comparisons and directional splits. [PR evidence](../editor-workbench-actions/README.md) |

## Release verification stages

| Stage | Evidence scope |
| --- | --- |
| Source and documentation | The source metadata, expected package names, current docs and links were checked during preparation. [Documentation review](documentation.md) · [Preparation transcript](preparation.log) |
| Candidate desktop and packages | Candidate `00a7304` passed the Rust workspace gate, 104 Qt tests, 20 C ABI checks and translation checks. The three local packages passed strict checksum, FUSE-free launch, CentOS 7 userspace and offline HDL checks. [Local verification, asset hashes and coverage limits](local-qa/README.md) |
| Promotion and public downloads | Record CI for the `main` PR and tag workflow, the merge commit, public asset sizes and SHA-256 digests, the rendered documentation and the `main`-to-`dev` sync PR. |

The PR links document feature-level verification preceding the release. The [release guide](../../docs/RELEASING.md#6-github-actions-验证与发布qt-产品线) defines the candidate, promotion and download checks.
