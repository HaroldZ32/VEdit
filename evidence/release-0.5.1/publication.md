# VEdit 0.5.1 publication verification

Annotated `v0.5.1` has object `8f51d7f5a3e337c53560d934e8fd8c64324ac4a6` and peels to `21e3503621bbd417c77b3a9dcfdbbfbd6d0f12ed`. Both were matched against the origin tag refs. [Public release](https://github.com/HaroldZ32/VEdit/releases/tag/v0.5.1) (ID 463049854) was published at `2026-11-30T07:47:59Z` and verified as latest stable.

[Run 46369304702](https://github.com/HaroldZ32/VEdit/actions/runs/46369304702) completed successfully. [Attempt 2](https://github.com/HaroldZ32/VEdit/actions/runs/46369304702/attempts/2).

| Job | Observed conclusion |
| --- | --- |
| [Validate and package Qt6 / Qt6 build and gates](https://github.com/HaroldZ32/VEdit/actions/runs/46369304702/job/141689537341) | success |
| [Validate and package Qt6 / Offline Scala dependencies](https://github.com/HaroldZ32/VEdit/actions/runs/46369304702/job/141689537421) | success |
| [Validate and package Qt6 / Pinned slang dependency](https://github.com/HaroldZ32/VEdit/actions/runs/46369304702/job/141689537793) | success |
| [Validate and package Qt6 / Rust services and C ABI](https://github.com/HaroldZ32/VEdit/actions/runs/46369304702/job/141689538927) | success |
| [Check release source](https://github.com/HaroldZ32/VEdit/actions/runs/46369304702/job/141689588285) | success |
| [Validate and package Qt6 / Qt6 release packages and CentOS 7 verification](https://github.com/HaroldZ32/VEdit/actions/runs/46369304702/job/141697769916) | success |
| [Publish verified packages and SHA256SUMS](https://github.com/HaroldZ32/VEdit/actions/runs/46369304702/job/141704472946) | success |

| Exact-attempt artifact |
| --- |
| [qt6-appimage-21e3503621bbd417c77b3a9dcfdbbfbd6d0f12ed-2](https://github.com/HaroldZ32/VEdit/actions/runs/46369304702/artifacts/15355539438) |
| [qt6-installer-21e3503621bbd417c77b3a9dcfdbbfbd6d0f12ed-2](https://github.com/HaroldZ32/VEdit/actions/runs/46369304702/artifacts/15355699159) |
| [qt6-manifest-21e3503621bbd417c77b3a9dcfdbbfbd6d0f12ed-2](https://github.com/HaroldZ32/VEdit/actions/runs/46369304702/artifacts/15357010757) |
| [qt6-packaging-logs-2](https://github.com/HaroldZ32/VEdit/actions/runs/46369304702/artifacts/15355833566) |
| [qt6-tarball-21e3503621bbd417c77b3a9dcfdbbfbd6d0f12ed-2](https://github.com/HaroldZ32/VEdit/actions/runs/46369304702/artifacts/15356921061) |

The public verifier completed anonymous byte streams at `2026-11-30T07:51:04.907644+00:00` and matched them to tag packaging and GitHub metadata. The sync helper matched that receipt to the live asset inventory and the tag packaging TSV, then fetched and checked the current `SHA256SUMS`.

| File | Tag and public bytes | Tag and public SHA-256 | PR (bytes and SHA-256) |
| --- | ---: | --- | --- |
| [VEdit-0.5.1-x86_64.AppImage](https://github.com/HaroldZ32/VEdit/releases/download/v0.5.1/VEdit-0.5.1-x86_64.AppImage) | 1,077,225,976 | `d100e375f1e18ebec28540112f8fdc90fac3702022dc726a87368b8bd99a3e02` | differ |
| [vedit-0.5.1-linux-x86_64.tar.gz](https://github.com/HaroldZ32/VEdit/releases/download/v0.5.1/vedit-0.5.1-linux-x86_64.tar.gz) | 1,617,233,797 | `9e4b8865734c5b380aee1302b356a7875636a15a6113ea8d3296a191925d9433` | differ |
| [VEdit-0.5.1-x86_64.run](https://github.com/HaroldZ32/VEdit/releases/download/v0.5.1/VEdit-0.5.1-x86_64.run) | 1,617,235,096 | `b7908de709451d090955d812d6bcf476dc8cf15561025a8b9eeca4864762afda` | differ |
| [SHA256SUMS](https://github.com/HaroldZ32/VEdit/releases/download/v0.5.1/SHA256SUMS) | 281 | `94fbac3a4f852d21c69180af0143dbf6106ea9da15d8ed2c7a1c811fc1dc4269` | differ |

## Live homepage

Live homepage observed at `2026-11-30T07:51:22+00:00`.

PNG response was 208,080 bytes, SHA-256 `dc8f44d42769df2e720ee293f046b441817a48a48a0ec2561a300424abcb3f4a`. [Rendered repository homepage](https://github.com/HaroldZ32/VEdit)

| Item | Link from rendered HTML | Resolved target |
| --- | --- | --- |
| User guide | [Rendered link](https://github.com/HaroldZ32/VEdit/blob/main/docs/USER_GUIDE.md) | [HTTP target](https://github.com/HaroldZ32/VEdit/blob/main/docs/USER_GUIDE.md) |
| Release notes | [Rendered link](https://github.com/HaroldZ32/VEdit/blob/main/docs/releases/0.5.1.md) | [HTTP target](https://github.com/HaroldZ32/VEdit/blob/main/docs/releases/0.5.1.md) |
| Latest stable download | [Rendered link](https://github.com/HaroldZ32/VEdit/releases/latest) | [HTTP target](https://github.com/HaroldZ32/VEdit/releases/tag/v0.5.1) |
| Workbench `img src` | [Rendered source](https://github.com/HaroldZ32/VEdit/raw/main/docs/images/vedit-workbench.png) | [PNG response](https://raw.githubusercontent.com/HaroldZ32/VEdit/main/docs/images/vedit-workbench.png) |

The [native xcb capture](workbench-image.md) was run by the capture author. Independent reviewer-2 rendered the local README, decoded and visually inspected the PNG, and matched the binary, translation catalogue and PNG hashes against the native session evidence at `bfa21b5d6e9b7dc7e841c13059076c19d120b64b`. The recorded PASS is `rec-20261130T025022-8d1eb4` in `loop-20261130T024611-bb31c6`, with `bun run verify:docs` exit 0 recorded as `ev-20261130T024930-00596b`. The reviewer observed three diagnostics in the Outline heading and two visible warnings in the list. The reviewer inspected the capture and session evidence. A fresh native reproduction was outside that review.
