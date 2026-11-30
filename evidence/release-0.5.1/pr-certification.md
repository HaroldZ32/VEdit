# VEdit 0.5.1 release PR certification

[PR #31](https://github.com/HaroldZ32/VEdit/pull/31) merged into `main` at `21e3503621bbd417c77b3a9dcfdbbfbd6d0f12ed`. The release head and Actions PR run head were `d23ef79faeeda5460a5dd796bc25c3ec958cea2c`. The workflow checked out the PR merge-test commit `39bd04a7aa7caf0d70b65105f0dd9ee0abb7390c`, also identified by the four exact-attempt package artifact names. Git confirms base `144acadab77cb45d1bd680beeee0108bedc21f21` as the first parent and the candidate as the second parent of both merges. The candidate, PR test and tag merge have tree `c4f16a432a87a35bda04839f3bad6537b29f1ff4`.

[Run 46363165987](https://github.com/HaroldZ32/VEdit/actions/runs/46363165987) completed successfully. [Attempt 1](https://github.com/HaroldZ32/VEdit/actions/runs/46363165987/attempts/1).

| Job | Observed conclusion |
| --- | --- |
| [Qt6 validation / Offline Scala dependencies](https://github.com/HaroldZ32/VEdit/actions/runs/46363165987/job/141662719723) | success |
| [Qt6 validation / Pinned slang dependency](https://github.com/HaroldZ32/VEdit/actions/runs/46363165987/job/141662719976) | success |
| [Qt6 validation / Rust services and C ABI](https://github.com/HaroldZ32/VEdit/actions/runs/46363165987/job/141662808872) | success |
| [Qt6 validation / Qt6 build and gates](https://github.com/HaroldZ32/VEdit/actions/runs/46363165987/job/141664135920) | success |
| [Qt6 validation / Qt6 release packages and CentOS 7 verification](https://github.com/HaroldZ32/VEdit/actions/runs/46363165987/job/141673923595) | success |

| Exact-attempt artifact |
| --- |
| [qt6-appimage-39bd04a7aa7caf0d70b65105f0dd9ee0abb7390c-1](https://github.com/HaroldZ32/VEdit/actions/runs/46363165987/artifacts/15353597213) |
| [qt6-installer-39bd04a7aa7caf0d70b65105f0dd9ee0abb7390c-1](https://github.com/HaroldZ32/VEdit/actions/runs/46363165987/artifacts/15353128692) |
| [qt6-manifest-39bd04a7aa7caf0d70b65105f0dd9ee0abb7390c-1](https://github.com/HaroldZ32/VEdit/actions/runs/46363165987/artifacts/15353716865) |
| [qt6-packaging-logs-1](https://github.com/HaroldZ32/VEdit/actions/runs/46363165987/artifacts/15353796688) |
| [qt6-tarball-39bd04a7aa7caf0d70b65105f0dd9ee0abb7390c-1](https://github.com/HaroldZ32/VEdit/actions/runs/46363165987/artifacts/15353597260) |

| File | PR package bytes | PR package SHA-256 |
| --- | ---: | --- |
| `VEdit-0.5.1-x86_64.AppImage` | 1,077,225,976 | `a340a8561723471a806092a30c7c48547e34706b178b712beec6ba19456aefc3` |
| `vedit-0.5.1-linux-x86_64.tar.gz` | 1,617,234,181 | `5b904d189d765d8bbc6c1b0c2d9afc98376adc31d304c79889eeda1b868729b3` |
| `VEdit-0.5.1-x86_64.run` | 1,617,235,480 | `47cc809ee19d9392514b83c9eb32024a1b35649dd2ff4ae899cde929a8a4c5a7` |
| `SHA256SUMS` | 281 | `cf152ea0991815f885e118362bd15c801d76f009c76c6b395e2dad04a6055a15` |

The PR size and hash rows are from the packaging job’s `package/81-release-assets.tsv`. The job ran the Qt6 release package and CentOS 7 checks. See [publication](publication.md) for the separate tag build and public downloads.
