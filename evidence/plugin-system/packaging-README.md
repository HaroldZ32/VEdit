# Base packages and optional Scala archive

## Final package candidate

The final packages use the repaired host with SHA-256 `bdc350444ef17585221187a1cbe38ffcfbad7e2df0bbba0ebc9724b687d702cf`. The corrected standalone Scala provider SHA-256 is `8105f6bce45f453b8ab95b9cbd82e487a5b4843bacdf932f9c7c553520940a65`. Rebuilding that provider and its package reproduced the earlier Scala archive byte-for-byte. [Base packaging and binary identity](packaging-final-base.log) · [Scala package build](packaging-final-scala.log) · [Four-asset SHA-256 manifest](packaging-final-SHA256SUMS)

| File | Bytes |
|---|---:|
| `VEdit-0.6.3-x86_64.AppImage` | 170,732,024 |
| `VEdit-0.6.3-x86_64.run` | 207,942,375 |
| `vedit-0.6.3-linux-x86_64.tar.gz` | 207,941,076 |
| `vedit-scala-plugin-0.6.3-linux-x86_64.tar.gz` | 1,254,729,869 |

All three base formats passed strict checksum, extracted payload identity, and clean-home startup. The final AppImage passed 325 app checks and 14 launcher-environment checks. The license and syntax isolation gates passed, including 50 isolation checks. The read-only, network-disabled CentOS 7 replay passed the C ABI fixture (20/20), confirmed the delivered HDL tool versions, discovered Scala in the original XDG data directory, ran the Scala CLI fixture, and generated `Counter.v` and `Counter.sv` with the prewarmed sbt examples. [Final runtime and license checks](packaging-final-runtime-gates.log) · [Final F2 isolation](packaging-final-f2.log) · [Final base CentOS checks](packaging-final-centos7-hdl.log) · [Final Scala installation check](packaging-final-centos7-scala.log)

The base AppDir assembled with a pinned Qt image and cached HDL inputs. It retains Scala syntax and excludes the Scala provider and toolchain. The local manifest fixture accepted the expected base and full asset sets and rejected a missing or corrupt Scala archive. Package launch checks used no-FUSE extraction and CentOS 7 userspace on the container host's kernel. [Manifest fixture](packaging-ci-fixture.log)

The AppImage, Scala archive and their two-file `SHA256SUMS` are in the ignored `target/plugin-release-candidate/` directory. For a local replay, mount Docker volume `vedit-plugin-pack-t15-151d0af` read-only at `/package` for the AppImage extract under `/package/app` and the base `.run` and `.tar.gz` under `/package/release`. Mount `vedit-plugin-pack-final-151d0af` separately and set `XDG_DATA_HOME` to its `data` directory for the Scala case. The two downloads in the worktree can be verified together with `sha256sum --check --strict SHA256SUMS`.
