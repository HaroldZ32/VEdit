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
