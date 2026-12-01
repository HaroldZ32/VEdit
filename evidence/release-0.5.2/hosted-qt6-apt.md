# Hosted Qt6 image APT failure

The `dev` push run failed in the Qt6 build image's package download step. The Ubuntu live mirrors returned 404 for indexed package versions, and the configured Ubuntu snapshots returned intermittent HTTP 500, 502 and 503 responses. The successful PR run used the identical source tree and image build instruction. It downloaded every package that the `dev` run could still not fetch after its final retry. A same-commit retry is the smallest supported recovery. The precise cause of the upstream 5xx responses is unknown.

| Run | Attempt | Commit | Qt6 job result |
| --- | --- | --- | --- |
| [PR #33 checks](https://github.com/HaroldZ32/VEdit/actions/runs/46426421880/attempts/1) | 1 | `28d4ff1cd406573f5bfa1751c78d614cb241d0de` | [141877723488](https://github.com/HaroldZ32/VEdit/actions/runs/46426421880/job/141877723488) succeeded with 101/101 CTests |
| [`dev` push](https://github.com/HaroldZ32/VEdit/actions/runs/46437449923/attempts/1) | 1 | `80736929a7666a474d72de8263d502705f1af438` | [141915802476](https://github.com/HaroldZ32/VEdit/actions/runs/46437449923/job/141915802476) failed before image export, Qt compilation or CTest |
| [`dev` failed-job retry](https://github.com/HaroldZ32/VEdit/actions/runs/46437449923/attempts/2) | 2 | `80736929a7666a474d72de8263d502705f1af438` | [142315893661](https://github.com/HaroldZ32/VEdit/actions/runs/46437449923/job/142315893661) was in progress when checked |

Both commits resolve to tree `87b0c76cd8b065551a3e4f1a6713a05136e59da8`. Both logs resolve the same base, `docker.m.daocloud.io/library/ubuntu@sha256:6a06111c3b0a8600feadb270aec771dc239bf407b25625f93f44ab00e11f4d3c`. The text of the APT `RUN` instruction at layer `#7 [qt6-build 3/4]` has SHA-256 `bb4a931ae9f106889225315d93ea2c7ff391fad2a43698bcbf05103ae7f10690` in both logs, after stripping the log prefix.

## APT observations

- In the `dev` log, `apt-get update` fetched 24.9 MB and returned 0 at lines 269–271. The `ca-certificates` download initially saw 503s and recovered at lines 344–345. The main `apt-get install --download-only` reached the final try after the existing 0, 15 and 45 second schedule. It returned 100 at line 2601. The final attempt downloaded `libkrb5-3` at line 2567. Lines 2570–2598 show live-mirror 404s and terminal snapshot 503s for `perl 5.40.1-7ubuntu0.3`, `libasound2-data 1.2.15.3-1ubuntu1.1`, `libexpat1-dev 2.7.4-1ubuntu0.2` and `libspa-0.2-modules 1.6.2-1ubuntu1.2`. Lines 2189–2193 also show snapshot 500 and 502 responses during the preceding try.
- In the PR log, the same Perl, ALSA and Expat versions downloaded at lines 1620, 1630 and 1632. The PipeWire packages received snapshot 500 responses at lines 1645–1646. The same `libspa-0.2-modules` version downloaded at line 2015. `libpipewire-0.3-0t64` received another 503 at line 2022, then downloaded at line 2390. APT returned 0 and entered the offline install at lines 2393–2394. Docker exported `vedit-qt6-build:local` with image ID `sha256:406cf296c73a6cdae08c98bee49028b9c75c765b26008827884db24359938044` at lines 5804–5805. CTest reported `100% tests passed, 0 tests failed out of 101` at line 6892.
- Pinned slang and Rust/C ABI were successful in both first attempts. The optional Scala and CentOS 7 package verification jobs were skipped. The PR's successful result covers the Qt6 validation job.

## Recovery and verification

The lead initiated the same-commit failed-job retry from GitHub Actions. The equivalent command for an authorized operator is `gh run rerun 46437449923 --failed`. Check attempt 2 for successful image export and a successful `Qt6 build and gates` job before recording a green `dev` baseline. The logs support a transient archive delivery failure. The prior recovery shows that the existing retry and fallback path can fetch the exact packages, so the evidence does not justify changing the image, dependency list, APT verification behavior or gates.

## Reproduce the comparison

The existing GitHub CLI cache holds both raw attempt 1 ZIP files. The line numbers above refer to `1_Qt6 validation _ Qt6 build and gates.txt` in each archive.

| Archive in `target/release-052-gh-cache/gh/` | SHA-256 |
| --- | --- |
| `run-log-46437449923-1796048294.zip` | `c6ac75c8255d0760770a173efda27c55cbf6ca62431e60b4a7e99603ae58cb03` |
| `run-log-46426421880-1796044480.zip` | `7910f4a30c5094792d28631bca2de6e7852f2736d1d403617b3e9cda42bdb467` |

```sh
git rev-parse '80736929a7666a474d72de8263d502705f1af438^{tree}' '28d4ff1cd406573f5bfa1751c78d614cb241d0de^{tree}'

git diff --name-status 28d4ff1cd406573f5bfa1751c78d614cb241d0de 80736929a7666a474d72de8263d502705f1af438

for archive in target/release-052-gh-cache/gh/run-log-46437449923-1796048294.zip target/release-052-gh-cache/gh/run-log-46426421880-1796044480.zip; do
  unzip -p "$archive" '1_Qt6 validation _ Qt6 build and gates.txt' |
    awk 'match($0, /#7 \[qt6-build 3\/4\] RUN/) {print substr($0, RSTART)}' |
    sha256sum
done

XDG_CACHE_HOME="$PWD/target/release-052-gh-cache" gh run view 46437449923 --attempt 2 --json attempt,headSha,status,conclusion,jobs
```
