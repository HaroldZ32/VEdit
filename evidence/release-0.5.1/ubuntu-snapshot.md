# Qt6 Ubuntu package downloads

The Qt6 image job in [GitHub Actions run 46343075845, attempt 2](https://github.com/HaroldZ32/VEdit/actions/runs/46343075845/attempts/2) failed before application compilation. APT had fetched 377 MB in 1 h 28 min 10 s when six snapshot payload requests ended in HTTP 503. The image step reported exit 100 at 5654.8 s. The raw job log is `.mpd/release-0.5.1-runtime/pr-final-attempt2/qt/image-build.log`, lines 1425–1433.

The Qt6 stage uses the official Ubuntu archive first for package payloads (`type:deb`), with the same timestamped snapshot as fallback. Only the snapshot can supply Release files and indexes. Both source stanzas retain the base image's Ubuntu `Signed-By`. APT checks payloads against the signed indexes, and the image build still checks each project-locked payload's SHA-256 and installed version. The CA bootstrap temporarily disables TLS peer verification while APT validates the Ubuntu signatures and package hashes. The subsequent update and package commands use normal TLS verification. HTTPS acquisition times out after 20 seconds of inactivity. Package operations use zero same-source retries and can try the next mirror. Strict metadata updates allow two retries.

## Verification

The cases used APT 3.2.0 from the Ubuntu base at digest `sha256:6a06111c3b0a8600feadb270aec771dc239bf407b25625f93f44ab00e11f4d3c`, using release branch base `bfa21b5d6e9b7dc7e841c13059076c19d120b64b` plus the Dockerfile change.

- `git diff --check`, `docker build --check --target qt6-build -f scripts/docker/Dockerfile.build scripts/docker`, and `bash build/gates/docs.sh` all exited 0. Docker reported `Check complete, no warnings found.` The docs gate reported `[docs] PASS: current release references match 0.5.1`.
- The clean image build fetched all four `InRelease` files and all 13 `Packages` indexes from the snapshot. It installed `ca-certificates=20260816ubuntu0.26.04.1` from the snapshot after an archive miss. The update after bootstrap hit all four snapshot `InRelease` files with TLS peer verification enabled.
- The clean image transaction fetched all six formerly failing packages from the archive. These were `qml6-module-qtquick-dialogs`, `qml6-module-qtquick-vectorimage-helpers`, `qt6-qmllint-plugins`, `qt6-qmlls-plugins`, `qt6-qmltooling-plugins` (all `6.10.2+dfsg-3`), and `libqt6svgwidgets6=6.10.2-2`. The local transitive install downloaded 634 payloads from the archive and 19 from the snapshot. APT reported 378 MB fetched in 2 min 27 s.

A separate APT probe used a read-only host CA bundle for TLS and the base image's Ubuntu keyring for signatures. APT authenticated all four snapshot `InRelease` files with fingerprint `F6ECB3762474EDA9D21B7022871920D1991BC93C` and acquired all 13 indexes from the snapshot. For each of the six affected packages the probe downloaded only from the archive and matched the SHA-256 from the signed index. The archive answered `404 Not Found` for `libc6=2.43-2ubuntu2.4`. APT then retrieved that exact package from the snapshot and verified SHA-256 `a613b457f3ff9c84ebd28af8a05afdec22605ad9aed87c71e3a6ae5170aeb9ca`, which also matches the project lock.

The probe also injected HTTP 503 and a stalled response on the first payload mirror. The authenticated snapshot payload passed in 10 s and 6 s respectively, with a 2 s HTTP inactivity limit for the local fault server. A same-size corrupted payload returned `Hash Sum mismatch`. A connection refusal at the snapshot returned an error with an empty lists directory, and a modified `InRelease` produced `BADSIG`. Each negative control returned APT exit 100. Neither metadata failure contacted the archive. The harness reported `ALL_ARCHIVE_FIRST_PROBES_PASS` and exited 0.

The probe script and raw output are `.mpd/release-0.5.1-runtime/ubuntu-snapshot-fix/probe.sh` and `probe-rerun.log` in the same directory. It runs in a disposable container from the pinned Ubuntu base with the script, prior fixture directory, host CA bundle and project lock mounted read-only.

## Clean image command

From the checkout root, using a writable Docker CLI configuration directory in the workspace:

```sh
docker build --no-cache --progress=plain --target qt6-build \
  --build-arg VEDIT_QT6_BASE_IMAGE=docker.m.daocloud.io/library/ubuntu@sha256:6a06111c3b0a8600feadb270aec771dc239bf407b25625f93f44ab00e11f4d3c \
  -f scripts/docker/Dockerfile.build \
  -t vedit-qt6-build:ubuntu-snapshot-agent37 scripts/docker
```

The build exited 0 and exported `vedit-qt6-build:ubuntu-snapshot-agent37` as image `sha256:d7935255ebfcf5147b3310f87a6c20ca04d092add9f6ebb56b57fb520a0b89c1`. The package layer took 319.3 s, including installation. All 22 locked `.deb` hashes and all 22 installed versions passed. BuildKit exported the image under the temporary tag.

The offline `apt-get check` and `dpkg --audit` passed. `cmp` reported equality with the original local image `sha256:809c8072ac65be85a15bfc010400f1a0b2cffa10966cfebd4e7dcd0b418360c1` for `build-image.txt`, `qt6-locked-packages.txt`, and the full 742-row `package-snapshot.txt`. The package snapshot SHA-256 is `ffadb786cc038139744380a176a4733ae8933e6ae5e5b3eddeb681988f36923b`. The audit exited 0.

Raw logs are `image-build-isolated.log` and `audit-image.log` in `.mpd/release-0.5.1-runtime/ubuntu-snapshot-fix/`. These checks cover the build image and its package inputs. Application compilation and hosted revalidation are separate checks.

## Hosted metadata failures and the reduced Qt6 source set

APT exited 100 during the first strict metadata update in both hosted attempts at release revision `5db8654b9cc55db2546d84054b3955a46e70cc0c`. Each path below is relative to the pinned snapshot base. The raw logs are `.mpd/release-0.5.1-runtime/pr-46355429200-qt-a{1,2}/qt/image-build.log`. [GitHub Actions run 46355429200](https://github.com/HaroldZ32/VEdit/actions/runs/46355429200)

| Attempt | Terminal path | HTTP result | Raw log line |
| --- | --- | --- | --- |
| 1 | `dists/resolute-security/multiverse/binary-amd64/Packages` | 502 | 98 |
| 1 | `dists/resolute-backports/universe/binary-amd64/Packages` | 404 | 99 |
| 2 | `dists/resolute-security/restricted/binary-amd64/Packages` | 404 | 72 |

The Qt6 stage now requests `main` and `universe` from `resolute`, `resolute-updates` and `resolute-security`. It clears inherited APT lists before the first update. Both CA phases use complete `APT::Update::Error-Mode=any` updates with at most three attempts, waiting 15 and then 45 seconds after a failure. APT keeps its authenticated lists between attempts. The snapshot `20261101T000000Z` supplies all signed metadata through the base image’s Ubuntu archive keyring. The live archive’s first-priority entry is still `type:deb`. The project lock still requires the same package versions and SHA-256 values.

Two clean local runs with the reduced sources passed both metadata updates and all 22 locked downloads. The dependency fetch then hit 16 temporary snapshot `.deb` errors in the first run and one connection failure for `libexpat1-dev` in the second. Independent direct GETs from the same snapshot fetched all 16 exact payloads and matched the sizes and SHA-256 values from the signed index. The final recipe applies the same bounded retry to the dependency download phase, which preserves completed downloads. APT then installs once with `--no-download` using the identical package arguments. The earlier build logs are `image-build-first-attempt.log` and `image-build-second-attempt.log` in `.mpd/release-0.5.1-runtime/ubuntu-metadata-agent42/`. The direct GET results are in `.mpd/release-0.5.1-runtime/ubuntu-fallback-agent43/evidence/pool-get.tsv`.

### Clean image and package comparison

From the repository root, the build used this command and the candidate Dockerfile later confirmed byte-for-byte identical to the tracked file.

```sh
scratch="$PWD/.mpd/release-0.5.1-runtime/ubuntu-metadata-agent42"
export DOCKER_CONFIG="$scratch/docker-config"
docker build --no-cache --progress=plain --target qt6-build \
  --build-arg VEDIT_QT6_BASE_IMAGE=docker.m.daocloud.io/library/ubuntu@sha256:6a06111c3b0a8600feadb270aec771dc239bf407b25625f93f44ab00e11f4d3c \
  -f "$scratch/Dockerfile.build" \
  -t vedit-qt6-build:ubuntu-metadata-agent42 scripts/docker
```

- The build exited 0 and exported Linux/amd64 image `sha256:7aacbbe268565c14fe417ea07bf213acaba4b40cafc348a6262eee9912340d3d`. Both strict updates and the dependency download passed on their first attempts. The first update fetched three `InRelease` files and all six amd64 package indexes from the pinned snapshot. The second hit all three `InRelease` files after CA installation with normal TLS. The configured index targets and actual fetch log contain none of the three previously failing paths.
- The build logged 656 package downloads from the archive and 21 from the pinned snapshot across CA bootstrap, locked downloads and dependency acquisition. The dependency phase fetched 378 MB and installed 653 packages. All 22 locked hashes passed in the build, and all 22 installed versions matched the project lock in the offline audit.
- The offline image audit exited 0. `apt-get check` passed and `dpkg --audit` was empty. Independently querying dpkg on the new image and on both prior images gave the same 742 installed `NAME=VERSION` rows. The sorted inventory SHA-256 is `cc79926c0ca53ba871aeb912c6a2ce65603c3d70d9ae197a77d7d5729d42e0e4`. The embedded manifest including architectures is byte-identical across all three images and has SHA-256 `ffadb786cc038139744380a176a4733ae8933e6ae5e5b3eddeb681988f36923b`. `build-image.txt`, the project lock and the base image’s keyring also passed byte comparisons.
- A disposable container ran the actual APT retry helper with the Ubuntu keyring and signed snapshot fixtures. Restoring a missing security index recovered on attempt two while the successful updates index stayed byte-identical. Tampering with `InRelease` produced `BADSIG` and returned APT exit 100 after attempt three even with older authenticated lists present. In a separate missing `.deb` case, APT kept a completed archive, recovered on attempt two and installed only after acquisition succeeded. The probe replaced waits with deterministic fault transitions and exited 0.
- `git diff --check`, `docker build --check --target qt6-build -f scripts/docker/Dockerfile.build scripts/docker` and `bash build/gates/docs.sh` exited 0. Docker reported `Check complete, no warnings found.` The docs gate reported `[docs] PASS: current release references match 0.5.1`.

The build, audit and retry logs are `image-build.log`, `audit-image.log` and `retry-probe.log` under `.mpd/release-0.5.1-runtime/ubuntu-metadata-agent42/`. The verified image is local. Hosted revalidation and application compilation were outside this check.
