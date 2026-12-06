# Linux x86_64 plugin release candidate

This 2026-12-05 receipt describes an earlier candidate. The [release guide](../../docs/RELEASING.md) describes the current packaging workflow.

The candidate was built from the `feat/plugin-system` worktree based on `b3c15c201469fc5827e540eb1c645bcfbc493508` with the current uncommitted plugin changes. PR #56 passed pinned slang and Qt6 validation in run 47474757352. The release and older optional Scala jobs were skipped on that `dev` PR. [PR checks](https://github.com/HaroldZ32/VEdit/actions/runs/47474757352)

## Build inputs and local limits

- The interim build used `sha256:92073e491e644a5f65f684355b51859714a1f21a72106e2d238b0a9964d58ae0` with the signed Ubuntu plugin development packages added. The canonical `qt6-build` stage was then built by `build_qt6_image` from the current Dockerfile as `vedit-qt6-build:vepk-candidate-20261205`, `sha256:eef5d09cf639998ef7d3834fc8f9d41e71f1f947be1afa2f673e14b07fca1050`. Docker reused the unchanged Qt6 toolchain layer and executed the new APT layer. An offline package query confirmed Ubuntu amd64 glibc `2.43-2ubuntu2.7`, `libarchive-dev 3.8.5-1ubuntu2.3` and `liblzma-dev 5.8.3-1ubuntu0.1`. Qt was 6.10.2, and KF6 and KTextEditor were 6.24.0.
- The normal CMake graph built `vedit-app`, `vedit-vepk`, `vedit-plugin-exec-bin` and `vedit-ksh-env-probe` in the isolated `vedit-vepk-release-builder:/candidate/qt`. The matching Rust library from the previous build of this worktree had SHA-256 `627505a6ca6b61d398b9d3243a6b304952c10ef988eed50aaa782cd5bbb54ec0`. Compilation used one worker after an earlier two-job compile exceeded available memory.
- AppDir assembly reused the existing F2 syntax build, the pinned Verible/slang/VHDL inputs, and the previous worktree's verified patched slang-server `0.3.1+2ad996f-vedit.9ca1b597c400`, SHA-256 `731727399ba3e83c8c33d7d3f0043b5555e847822422efa866173f2a77399a35`. For this cached input only, assembly verified the Slang artifact against its original recipe before the plugin development-package additions; fresh CI builds Slang with the current recipe.
- The bundled loader resolved `vedit-vepk`, libarchive, liblzma and their transitive dependencies inside AppDir. The loader reports Ubuntu glibc `2.43-2ubuntu2.7` with the ELF ABI note `Linux 3.2.0`. The pinned test image `sha256:be65f488b7764ad3638f236b7b515b3678369a5124c47b8d32916d6487418ea4` provides CentOS 7 glibc 2.17 on the host's Linux kernel.
- Native integration and pack staging use isolated Docker tmpfs paths. Workspace `target/vepk-release-evidence/` holds raw builder and assembly logs. Original caches, user files and prior delivered assets were retained.

## Interim evidence

| Asset | Bytes | SHA-256 |
|---|---:|---|
| `VEdit-0.6.3-x86_64.AppImage` | 171665912 | `596572739867cba1d2f54e0609f391ea911edc9a398fbadc6971f54744f4415e` |
| `VEdit-0.6.3-x86_64.run` | 208930790 | `c744caf09db6af12cff45d774c85c305a7d7cb5639b9f64213b109dcf09b2f6a` |
| `vedit-0.6.3-linux-x86_64.tar.gz` | 208929491 | `34a84138850e8f8c7b4bdbea6bb2f065a04e77ecb36beca49ebce2ce54db9cc3` |
| `vedit-scala-1.0.0-linux-x86_64.vepk` | 677354712 | `f4d958f986d8434a35d4727ac792d9cae83f5ace0103fccb92f02c9bf727eef6` |
| `vedit-spinalhdl-1.0.0-linux-x86_64.vepk` | 108147432 | `129f2cc5439dc2aa637c3971223b4f602a088b0366c81817d5868e65e3ce429f` |
| `vedit-chisel-1.0.0-linux-x86_64.vepk` | 90706528 | `c3d51a1e5bc9a76bf52718c7e0dc3e87e2ba201c4809c3f4ab2fa57a63b35fc7` |

Interim packages were staged in `vedit-vepk-release-builder:/candidate/release` and `vedit-language-work:/work/{candidate-20261205,final-candidate-20261205}`. The Docker service restart later reclaimed those temporary mounts. Their measured hashes remain recorded here, and the prior delivery volumes were untouched. Scala's preset 8 attempt was killed by the kernel while other container jobs were active. A serial preset 6 run completed in 5m02s, with observed packer RSS of 112 MiB at 4m22s. The interim SpinalHDL and Chisel archives used preset 8 and took 40 and 53 seconds.

The exact AppImage passed independent CentOS 7 installer transaction checks and native and Java subprocess mapping checks. The runtime evidence records private glibc 2.43 in native children, Java and their grandchildren, host glibc 2.17 for a host script, and actual static firtool 1.160.0. [Runtime mapping log](../plugin-runtime/candidate-centos7-mappings.log)

`build/gates/docs.sh`, `git diff --check`, YAML and shell syntax, and release asset list checks passed. Altering a synthetic asset after checksumming caused `ci-qt6.sh release-assets ... with-plugins` to reject the release set.

## Final base packages

The final editor and package manager were linked and assembled in `vedit-vepk-final-builder-20261205` from the canonical Qt6 image. The three focused package and native host CTests passed. The AppDir contained 5,461 files totaling 529,349,603 bytes, and `verify-not-shipped.sh` passed all nine checks.

| Asset | Bytes | SHA-256 |
|---|---:|---|
| `VEdit-0.6.3-x86_64.AppImage` | 171657720 | `2a0a5b9b0d369184434a9d0a202aa39912f26a6bee4e7cb8b9220b52716f42b9` |
| `VEdit-0.6.3-x86_64.run` | 208967342 | `626655506933cade5efe9eb0c0a5538b4abfc6894a7a056b9e0b4883a87c63a0` |
| `vedit-0.6.3-linux-x86_64.tar.gz` | 208966043 | `00a80a66a9c1389590ebd31e932c88e02e7852fd1405456d47986d2aa4948c75` |

The two AppImage builds matched byte-for-byte. The `.run` embedded payload matched the release-format `.tar.gz` byte-for-byte. The independent exact final AppImage check passed on CentOS 7, including launch, generic manifest contributions, a successful installation lifecycle, and preservation of state when an external dependent blocked a package change. The hosted PR baseline above covers the earlier revision.

## Final plugin and developer archives

`packaging/plugins/build-release.sh` used the final AppImage's `AppRun`, installer ELF and private closure against the frozen offline provider staging. It validated and inspected each `.vepk` and checked the included manifest against the provider's source manifest. All three archives use one XZ stream with LZMA2, CRC64 and an 8 MiB dictionary under preset 6. `xz --list -vv` reported 9 MiB of decoder memory each. The three packs took 4m52s, 34s and 38s in the order shown.

| Asset | Download bytes | Staged bytes | SHA-256 |
|---|---:|---:|---|
| `vedit-scala-1.0.0-linux-x86_64.vepk` | 677450328 | 1093834106 | `6efd27d8181e665fa7ac83164199d8a4af2dd1a3dc17c4a4b554f0d727935235` |
| `vedit-spinalhdl-1.0.0-linux-x86_64.vepk` | 108439708 | 118924054 | `45c00718a9790036e49fd677d05373b09d45711450dd65aecb5eb185a8c98e7f` |
| `vedit-chisel-1.0.0-linux-x86_64.vepk` | 91024896 | 144287508 | `5cae625ba4255b9e52a4cec46c033f7c4bcc8f320d30aea0142c859e73dc65aa` |
| `vedit-plugin-sdk-0.6.3-linux-x86_64.tar.gz` | 21642 | — | `98b80b513b6ced7404d1381504186a3e324c3f5a75024c3e7a9b12dd9f70faee` |
| `vedit-plugin-template-0.6.3-linux-x86_64.tar.gz` | 7974 | — | `bdf1bd15ac9c904be82f4e5977cf0280de4bb043beea8c5f3acb4dda12f76487` |

The `libvedit_scala.so` contained in the Scala archive matched the final descriptor-driven Scala module, SHA-256 `1cf2fc5a6ff0ae500cfd5f6f31db200f485ab67737d2019bf65b740b4b05965d`. The Scala package supplies the common JDK, tools and reusable cache bytes. The SpinalHDL and Chisel packages supply their own dependency seeds, manifests, descriptors and examples.

The independent `verify-release.sh` retry passed with frozen evidence ID `ev-20261205T045413-b4876d`. It ran on CentOS 7 glibc 2.17, Linux x86_64 kernel `7.0.0-43-generic`, with no network and read-only AppImage and archives. The final release passed empty startup, missing dependency rejection, unsuccessful update and removal preservation, standalone Scala CLI and sbt, and both HDL profile combinations. SpinalHDL emitted `Counter.v` and Chisel emitted `Counter.sv`, each separately and with both installed. Combined startup loaded Scala, Chisel and SpinalHDL in that order. The first run was interrupted by an out-of-memory Docker service restart. The host artifacts survived and their checksums matched on retry. The independent final SDK replay also passed the native C++ and Rust ABI, package, install and real xcb editor checks.

## Historical staging and verification

The AppImage, three `.vepk` files, SDK and template were staged under `target/vepk-final-20261205/`. `SHA256SUMS` covers these six files and `SHA256SUMS.plugins` covers the three plugins and two developer archives. `SHA256SUMS.release` covers all eight release assets. [Exact manifest digests](t13-receipts.log)

The Rust SDK resource visitor repair changed the two developer archives. A rerun of `scripts/package-plugin-sdk.sh` reproduced both revised files byte-for-byte. The AppImage, three `.vepk` files and both alternate base formats retained their original checksums. Superseded developer archives and manifests are preserved under `target/vepk-release-evidence/t13-superseded/`.

The independent frozen CentOS 7 gate passed again with the refreshed receipts. The independent standalone replay on the exact refreshed archives passed resource enumeration for both starters, both ABI checks, packaged installation, and real editor commands and the Rust control action. Verdict `rec-20261205T052409-354f74`. [Frozen gate excerpt](t13-frozen-gate.log) · [Standalone replay](../vepk-review/standalone-final-sdk.log)

BuildKit `docker buildx build --check` accepted the Dockerfile extracted from the refreshed template, resolved its pinned Ubuntu base and reported zero warnings. The independent native replay used the template's `VEDIT_PLUGIN_DEV_IMAGE` override. Local disk usage precluded a fresh install of the image layers. The hosted plugin job invokes `docker-test.sh` with the shipped Dockerfile and its default image input. [Dockerfile check](t13-template-dockerfile-check.log)

After the Docker restart, metadata-preserving SquashFS extraction of the final AppImage and a rerun of `build-release-packages.sh` reproduced all three base package hashes above. The alternate formats were staged in the live `vedit-vepk-delivery-final-20261205:/delivery` Docker tmpfs because the workspace disk has about 160 MiB free. A read-only, networkless CentOS 7 run executed both `.tar.gz` and `.run` through `--version` and `--vepk --help` successfully. Raw logs are `target/vepk-release-evidence/recovered-base-exact.log` and `target/vepk-release-evidence/final-alt-centos7.log`.
