# Independent Linux release review

**PASS** for the final local artifact set at integrated source `1a29f8fc96da9d2e4399714225a871a92d7ef66a`. The bound verdict is `rec-20261205T052409-354f74` on `loop-20261205T052050-cc7d1c`. The frozen CentOS gate passed as `ev-20261205T052201-d62539` after the SDK and template gained resource-enumeration parity. The host source was `9348a216fc6a75de1f4e25f9b68a76c2976fdf47`, the provider source was `7f5a09c001a079558ca29ab21a3421233c9fb3d0`, and the packaging source was `30b01b3121ba693cb5446149c19d979043521299`. [Final checksums](SHA256SUMS.reviewed) · [Final frozen gate](linux-final-release-gate.log)

| Artifact | Download bytes | Installed plugin bytes |
| --- | ---: | ---: |
| `VEdit-0.6.3-x86_64.AppImage` | 171,657,720 | — |
| `vedit-scala-1.0.0-linux-x86_64.vepk` | 677,450,328 | 1,094,031,826 |
| `vedit-spinalhdl-1.0.0-linux-x86_64.vepk` | 108,439,708 | 118,936,014 |
| `vedit-chisel-1.0.0-linux-x86_64.vepk` | 91,024,896 | 144,297,328 |
| `vedit-plugin-sdk-0.6.3-linux-x86_64.tar.gz` | 21,642 | — |
| `vedit-plugin-template-0.6.3-linux-x86_64.tar.gz` | 7,974 | — |

## What ran

- The frozen gate used an offline CentOS 7 `linux/amd64` container with glibc 2.17 and a read-only AppImage and archive input. An empty installation started cleanly. Scala alone ran Scala CLI and sbt. Scala with each provider separately and both providers together generated real `Counter.v` and `Counter.sv` from separate writable projects, with provider trees read-only during execution. Missing dependencies, duplicate installation, removal of an in-use base, and a version-breaking replacement failed. The final removal restored an empty catalog. [Gate log](linux-final-release-gate.log)
- Independent package tests ran the final AppImage utility on CentOS 7. Deterministic packs retained identical hashes across timestamp and mode changes. A relative resource link stayed intact, a missing generic contribution and truncated XZ stream were refused, and an active external dependant prevented default-root replacement or removal without changing the installed bytes. The same mutations succeeded once the dependant was outside the active roots. [Transaction log](package-repairs.log)
- The actual archives installed with an empty `PATH` through the bundled utility. The AppDir, archive mount, user-data root, cache, host command path and Scala project used paths containing spaces. All providers started, `SCALA-PATH-WITH-SPACES-OK` printed offline, and the editor resolved the supplied Git probe through the host `PATH` with host glibc 2.17 and no `LD_LIBRARY_PATH`. Inventory counted zero SpinalHDL JARs, Chisel JARs or firtool in Scala, five SpinalHDL JARs in SpinalHDL, and two Chisel JARs plus firtool in Chisel. Common JDK and dependency ownership is documented alongside measurements from the provider build. [Whitespace and inventory log](whitespace-content.log) · [Provider evidence](../plugin-system/vepk-languages/README.md)
- `/proc` maps on CentOS 7 showed AppDir glibc 2.43 in a native ELF parent and grandchild and in Java and its native grandchild. The host rejected the direct `GLIBC_2.34` control. The helper preserved `$ORIGIN` and JDK-private libraries, passed the static firtool case, and a shell script used the host interpreter and glibc. The final AppImage launcher wrapper, native launcher, loader and libc matched the mapped witness bytes. [Mapping replay](runtime-mappings.log) · [Final wrapper and library comparisons](package-repairs.log) · [Final native launcher comparison](runtime-helper-match.log)
- The final SDK and template were unpacked into a fresh directory. With no VEdit checkout mounted, the offline Docker harness built the C++ and Rust samples. Both reported `resources PASS` across the dynamic host-table callback boundary, then both passed their ABI checks. The final packaged utility validated and installed them. Native xcb input invoked both commands and the Rust button. The replay checked the final archive hashes before extraction. [Final SDK replay](standalone-final-sdk.log)
- Native xcb input clicked the real **Project → Run Scala Project** command, and the Scala fixture wrote its JVM PID. **Project → Stop Scala Run** terminated that JVM. With Scala and only the corresponding extension installed, the same GUI command generated the two RTL files. Their hashes matched the independent provider lane. [Native language replay](gui-languages.log) · [Replay driver](gui-languages.sh)

## Reproduction

From the workspace root, the frozen gate ran:

```sh
env -C .mpd/worktrees/plugin-system \
  VEDIT_CENTOS_PROBE_IMAGE=docker.m.daocloud.io/library/centos:7 \
  bash packaging/plugins/verify-release.sh \
  target/vepk-final-20261205/VEdit-0.6.3-x86_64.AppImage \
  target/vepk-final-20261205
```

The standalone test ran the following from a fresh directory containing only the extracted template. The cached developer image resolved to `sha256:ac2503666e107dd58b61bca71f1eff9c3729524aff319790d388792e2ac855f7`.

```sh
VEDIT_PLUGIN_DEV_IMAGE=vedit-plugin-dev:t5-cached-native \
  bash docker-test.sh /absolute/path/to/vedit-plugin-sdk-0.6.3-linux-x86_64.tar.gz \
  /absolute/path/to/VEdit-0.6.3-x86_64.AppImage
```

The native language replay used the same developer image, `--network none --read-only --cap-drop ALL`, a writable executable `/tmp` tmpfs and read-only mounts for the six-file release set and replay driver. The container entry point was `/usr/bin/timeout` with arguments `400 xvfb-run -a -s '-screen 0 1280x900x24' bash /gui-languages.sh /artifacts`.

## Alternate base formats and hosted verification

The release lane reproduced the final `.run` and `.tar.gz` from the same verified AppImage data and checked each launcher and its package-manager entry point on network-isolated CentOS 7. The release lane recorded the alternate-format byte counts and SHA-256 values in its evidence. [Release evidence](../vepk-release/README.md)

## Bounds

The first frozen run ended with Docker exit 125 after its kernel OOM kill and automatic daemon recovery. A serial retry passed without a gate or artifact change. The later resource parity review also passed with the refreshed SDK and template. The earlier verdict `rec-20261205T050133-3e3a2a` used the [earlier receipt](SHA256SUMS.first-review), [earlier gate log](linux-release-gate.log) and [earlier SDK log](standalone-sdk.log). The [first resource ABI replay](standalone-resource-sdk.log) preceded the final SDK test-source lint correction. The first native language run printed the Scala marker, which OCR split. The successful replay verified cancellation through the JVM PID instead. These checks used the host's Linux `7.0.0-43-generic` kernel and AppImage extraction. A historical CentOS 7 kernel, FUSE and hosted publication remain unexercised by this lane. The hosted results observed during this review still covered PR head `b3c15c201469fc5827e540eb1c645bcfbc493508`. Qt and slang passed, and the release and Scala jobs were skipped. [PR #56](https://github.com/HaroldZ32/VEdit/pull/56)
