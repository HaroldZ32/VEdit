# VEdit 0.5.2 release PR CI

[PR #34](https://github.com/HaroldZ32/VEdit/pull/34) targets `main` at `21e3503621bbd417c77b3a9dcfdbbfbd6d0f12ed` from `release/0.5.2` at `5e709ff9cee540b3a2d0a6c190b048d88910ca13`. [CI run 46552714550, attempt 1](https://github.com/HaroldZ32/VEdit/actions/runs/46552714550/attempts/1) reports the PR head as `head_sha`. The checkout log for the Scala job confirms it tested `6ea1e01c62f3d51beca0efc2ce569b32785e992d`, the merge-test commit returned by GitHub's `refs/pull/34/merge`. Its first parent is the PR base and its second parent is the PR head. The GitHub commit API and local `git rev-parse 'HEAD^{tree}'` both returned tree `91b80894a9605fee11bd3d9231f43728d77874fb`. The local tracked worktree and index matched HEAD when checked.

## Attempt 1 result

The workflow reached `completed/failure` at `2026-12-01T01:49:54Z`. `gh run watch 46552714550 --repo HaroldZ32/VEdit --interval 30 --exit-status` exited 1. All four jobs that ran had the same `6ea1e01…` checkout in their logs.

| Hosted job | Terminal result |
| --- | --- |
| [Pinned slang dependency](https://github.com/HaroldZ32/VEdit/actions/runs/46552714550/job/142319922253) | Success. Rebuilt on a cache miss and `build/slang/out/slang: OK`. |
| [Offline Scala dependencies](https://github.com/HaroldZ32/VEdit/actions/runs/46552714550/job/142319922724) | Failure. `Build the pinned Scala payload and prewarm its offline caches` exited 1. The launcher received HTTP 429 for `org.scala-sbt:sbt:1.13.1` at `repo1.maven.org`, directly and via the Scala sbt Maven releases endpoint. The asset upload step was skipped. |
| [Rust services and C ABI](https://github.com/HaroldZ32/VEdit/actions/runs/46552714550/job/142322660547) | Success. Built and checked Rust and uploaded C ABI inputs. |
| [Qt6 build and gates](https://github.com/HaroldZ32/VEdit/actions/runs/46552714550/job/142324987458) | Success. CTest 101 passed, 0 failed. Docs gate confirmed 0.5.2. Translation gate counted 1,909 finished, zero unfinished and zero untranslated. F2 and package inputs built successfully. |
| [Qt6 release packages and CentOS 7 verification](https://github.com/HaroldZ32/VEdit/actions/runs/46552714550/job/142332535632) | Skipped because the Scala dependency failed. The attempt produced no release package artifacts or `package/81-release-assets.tsv`. |

| Exact-attempt artifact | Archive bytes | Archive SHA-256 |
| --- | ---: | --- |
| [slang-1](https://github.com/HaroldZ32/VEdit/actions/runs/46552714550/artifacts/15441903004) | 3,447,239 | `ca53b03c8bd3e86a70e97a040149edeb6bb0cb849d5782413476093c6f9b588d` |
| [ffi-1](https://github.com/HaroldZ32/VEdit/actions/runs/46552714550/artifacts/15442532672) | 17,063,039 | `979f17504ea56971a666e7cde93577a7c99aef40d71f2110dec6ec41743d2a59` |
| [qt6-package-inputs-1](https://github.com/HaroldZ32/VEdit/actions/runs/46552714550/artifacts/15443018679) | 57,986,908 | `9f1ab23bb6218a0f9c7e8e6b64c2fb398aa584316e6b350952973da809b26bcc` |
| [qt6-build-logs-1](https://github.com/HaroldZ32/VEdit/actions/runs/46552714550/artifacts/15442963521) | 100,983 | `9e1c0ecc8b5b1b76e0de37bceb3732591b392935a8d8f1074686627d757fa507` |

Independent read-only downloads matched Slang tar member `build/slang/out/slang` to the candidate pin `63cb60a05f6ca57f648b8e2ef6de61ee0a3132c1c9d481f831dba52388832252`. In `ffi-1`, the extracted header SHA-256 `58f870dead188b27a4633befa93ebb1f7b5a4583ef250eb7bcf1468adac6acda` matched the tracked candidate header and the FFI library archive had SHA-256 `f415eda937941ebdbf64efb6da30fc2cbe772d58f669657eb590e17f94f5dd6b`.

The package names expected from a successful retry are `VEdit-0.5.2-x86_64.AppImage`, `VEdit-0.5.2-x86_64.run`, `vedit-0.5.2-linux-x86_64.tar.gz` and `SHA256SUMS`. Their sizes and hashes require the successful packaging attempt's TSV.

## Scala dependency diagnosis

At `2026-12-01T01:46Z`, checks from the local environment returned HTTP 200 from both Maven Central hostnames for the sbt 1.13.1 POM, JAR and their detached `.asc` files. The host pairs were byte-identical. The POM SHA-256 was `611ba8d7ec644876176eefeb8001aa9187b96b35ab737eff35df473941c7c872` and the JAR SHA-256 was `260864eeb66818eb5e373ce0e60a12b99921083a1e5252409117c455cc07308a`. This compares the detached signature files byte for byte. The Scala sbt Maven release endpoint redirected to `repo1.maven.org`. Availability from the affected Actions runner remains to be established by a fresh run. [Failed hosted job](https://github.com/HaroldZ32/VEdit/actions/runs/46552714550/job/142319922724)

A local scratch check used the existing hash-verified sbt 1.13.1 launcher and packaged Temurin 21. A repository file with only the alternate Central endpoint moved both boot and project dependency cache entries to that host, even with `sbt.override.build.repos=false`. A second cold check declared the alternate endpoint `bootOnly` before the built-in `maven-central` entry. It fetched the sbt POM from `repo.maven.apache.org` and the project's Scala 2.13.18 POM from `repo1.maven.org`. `show externalResolvers` reported the default project resolver, and the one-file Scala compile passed. The narrow configuration can preserve the runtime cache URL if the launch-time 429 recurs. The full no-network package and hardware example checks still require a hosted pass. [sbt launcher configuration](https://www.scala-sbt.org/1.x/docs/Launcher-Configuration.html)

## Publication observer prepared

The scratch-only `target/release-0.5.2-observer/verify-publication.sh` accepts the version, annotated tag's merge commit, tag build's `81-release-assets.tsv`, and candidate workbench PNG SHA-256. It compares public metadata to the tag build TSV, independently hashes downloaded package streams and `SHA256SUMS`, and checks the hydrated README's guide, release notes, latest stable URL and workbench image on the default branch. Shell syntax and an isolated successful fixture passed. A changed asset stream was rejected. The previous tag's exact attempt 2 packaging TSV matched the four rows returned by the anonymous release API, and a streamed GET of its published workbench PNG matched both size and SHA-256. Actual `v0.5.2` downloads and public homepage verification await publication.
