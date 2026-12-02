# VEdit 0.5.2 publication verification

**PASS.** [Tag workflow 46567818758, attempt 1](https://github.com/HaroldZ32/VEdit/actions/runs/46567818758/attempts/1) completed successfully at `2026-12-01T04:00:58Z`. GitHub published [VEdit v0.5.2](https://github.com/HaroldZ32/VEdit/releases/tag/v0.5.2) as stable release `464262809` at `2026-12-01T04:00:55Z`. Anonymous downloads of all four public assets matched the tag build receipt, and the rendered repository README checks passed. The observer ran from `04:01:03Z` to before `04:03:51Z` UTC.

## Tag and hosted workflow

The [public tag ref](https://api.github.com/repos/HaroldZ32/VEdit/git/ref/tags/v0.5.2) names annotated tag object [`698d42a83dbf3e7e2f08ca55f0077b92b8336ba1`](https://api.github.com/repos/HaroldZ32/VEdit/git/tags/698d42a83dbf3e7e2f08ca55f0077b92b8336ba1), which points to `main` merge commit [`80e268caa8054aa04c1c242225f338ab30d8c8f6`](https://github.com/HaroldZ32/VEdit/commit/80e268caa8054aa04c1c242225f338ab30d8c8f6). Its parents are previous `main` `21e3503621bbd417c77b3a9dcfdbbfbd6d0f12ed` and candidate `d8db1bf5bbdbba7a15b706c76aa463c1f5490576`. The merge, candidate and successful PR merge-test share tree `d8bd82ab7811ca9871e59f7fbf62ad6056f6c66d`. The Actions attempt API records a `push` of `v0.5.2` to `.github/workflows/release.yml` with the merge commit as `head_sha`. All seven job checkout logs record that commit.

| Job | Result |
| --- | --- |
| [Check release source](https://github.com/HaroldZ32/VEdit/actions/runs/46567818758/job/142371113245) | Passed the annotated version tag and `main` first-parent merge checks. |
| [Pinned slang dependency](https://github.com/HaroldZ32/VEdit/actions/runs/46567818758/job/142371180067) | Passed the binary pin check. |
| [Offline Scala dependencies](https://github.com/HaroldZ32/VEdit/actions/runs/46567818758/job/142371180005) | Built and prewarmed the pinned offline Scala payload. |
| [Rust services and C ABI](https://github.com/HaroldZ32/VEdit/actions/runs/46567818758/job/142373958452) | Passed and uploaded the C ABI inputs. |
| [Qt6 build and gates](https://github.com/HaroldZ32/VEdit/actions/runs/46567818758/job/142375649538) | CTest recorded 94 passed, seven skipped and zero failed out of 101. The diagnostic product check passed in 7.24 s. Xvfb, translation and F2 package inputs passed. |
| [Qt6 packages and CentOS 7 verification](https://github.com/HaroldZ32/VEdit/actions/runs/46567818758/job/142382983361) | Passed F2 runtime checks, FUSE-free launches of all three formats and the CentOS 7 userspace probe. Uploaded three verified packages, `SHA256SUMS` and the packaging logs. |
| [Publish verified packages and SHA256SUMS](https://github.com/HaroldZ32/VEdit/actions/runs/46567818758/job/142386731655) | Checked transferred files, matched uploaded asset metadata to its receipt, then published the release. |

## Independent public downloads

`package/81-release-assets.tsv` came from the [attempt 1 packaging log archive](https://github.com/HaroldZ32/VEdit/actions/runs/46567818758/artifacts/15449773980). The observer independently downloaded that archive and the [attempt 1 manifest archive](https://github.com/HaroldZ32/VEdit/actions/runs/46567818758/artifacts/15451121807) by artifact ID and matched both ZIP files' size and SHA-256 to the Actions API. The public manifest is byte-identical to the extracted Actions manifest. Its three checksum lines agree with the tag TSV and the public [release API inventory](https://api.github.com/repos/HaroldZ32/VEdit/releases/tags/v0.5.2).

The observer used anonymous HTTPS GETs to read the complete payload of each public file, measured bytes and computed SHA-256 locally. All four matched the corresponding tag receipt row and GitHub API size and digest. The total transfer comprised 4,312,346,944 asset bytes. The file hashes below apply to the public payloads. Actions artifact links refer to ZIP archives with their own hashes.

| Public file | GitHub asset ID | Bytes | File SHA-256 | Attempt 1 Actions artifact |
| --- | ---: | ---: | --- | --- |
| [VEdit-0.5.2-x86_64.AppImage](https://github.com/HaroldZ32/VEdit/releases/download/v0.5.2/VEdit-0.5.2-x86_64.AppImage) | 815687014 | 1,077,443,064 | `b7fbe996238e5ac08c1f42e30989f3de697c705a8df5465f760e7cb2fe12d97f` | [15450474324](https://github.com/HaroldZ32/VEdit/actions/runs/46567818758/artifacts/15450474324) |
| [VEdit-0.5.2-x86_64.run](https://github.com/HaroldZ32/VEdit/releases/download/v0.5.2/VEdit-0.5.2-x86_64.run) | 815687018 | 1,617,452,449 | `7d77ec1ef269c8a51824f7ae3b6b297c0da25fb34f4391b2c2e23dbcea35855a` | [15449589650](https://github.com/HaroldZ32/VEdit/actions/runs/46567818758/artifacts/15449589650) |
| [vedit-0.5.2-linux-x86_64.tar.gz](https://github.com/HaroldZ32/VEdit/releases/download/v0.5.2/vedit-0.5.2-linux-x86_64.tar.gz) | 815687015 | 1,617,451,150 | `c8dfc0718c22b3520006f74233ee8a968a2b0487b6b93527f6c8bbac7c49fd28` | [15450637727](https://github.com/HaroldZ32/VEdit/actions/runs/46567818758/artifacts/15450637727) |
| [SHA256SUMS](https://github.com/HaroldZ32/VEdit/releases/download/v0.5.2/SHA256SUMS) | 815687016 | 281 | `232870cf5b3bb77518a488c396e1febd62c5a59a20ab1330f10b037f48b2088a` | [15451121807](https://github.com/HaroldZ32/VEdit/actions/runs/46567818758/artifacts/15451121807) |

## Live repository README

The rendered [repository homepage](https://github.com/HaroldZ32/VEdit) on default branch `main` contained working links to the [user guide](https://github.com/HaroldZ32/VEdit/blob/main/docs/USER_GUIDE.md) and [v0.5.2 release notes](https://github.com/HaroldZ32/VEdit/blob/main/docs/releases/0.5.2.md). Both destinations returned HTTP 200. The homepage's [latest release link](https://github.com/HaroldZ32/VEdit/releases/latest) resolved to v0.5.2 and the [latest-release API](https://api.github.com/repos/HaroldZ32/VEdit/releases/latest) independently reported that same stable release ID. The published release body matched the tagged release notes after normalizing CRLF and terminal blank lines.

The [rendered workbench PNG](https://github.com/HaroldZ32/VEdit/raw/main/docs/images/vedit-workbench.png) downloaded at 208,080 bytes and matched the verified candidate SHA-256 `dc8f44d42769df2e720ee293f046b441817a48a48a0ec2561a300424abcb3f4a`. A second observation of the tag ref, release ID and asset inventory agreed with the first.

## Local receipts

The scratch directory `target/release052-verification/tag-46567818758-attempt-1/` contains the run and job summaries, artifact metadata, `81-release-assets.tsv`, `actions-SHA256SUMS`, `public-SHA256SUMS`, `public-inventory.json`, `latest-release.json`, and `public-observation.log`. The packages were hashed as streams and the small receipts were retained. See [pr-success.md](pr-success.md) for the successful PR build evidence.
