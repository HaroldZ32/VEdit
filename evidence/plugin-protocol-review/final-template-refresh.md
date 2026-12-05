# Independent verification of the corrected author archives

**PASS.** The refreshed template packed, installed, and updated Hello Panel in the real X11 editor on clean CentOS 7. The same AppImage and archives passed the frozen author GUI gate. Verification record `rec-20261205T094143-0b1255`. [CentOS 7 GUI receipt](final-template-centos7-gui.log) · [Author gate receipt](final-template-author-gui.log)

| Verified input | SHA-256 |
| --- | --- |
| `VEdit-0.6.3-x86_64.AppImage` | `a5338d7b6f2f6546b30fea6b3278b48a3859c57d801227d0738dee7986073286` |
| `vedit-plugin-sdk-0.6.3-linux-x86_64.tar.gz` | `bcd84efff3a533c07dfc225046f0d6c582415ea8da85e70398a7ab9a8dc4cdee` |
| `vedit-plugin-template-0.6.3-linux-x86_64.tar.gz` | `a6b7ce0a23652426923373fa40206ebe15c662c21f4e4d294c77e22f6ed1cd5b` |
| `SHA256SUMS` | `03d4def91c40eea0ea72d1791511089dfae7ee2c4ec900c2a8ab7f57bb120db9` |
| `hello-panel.vepk` built from the refreshed template | `8d8b6c8ab3b19235a3efa02dab30adfa70060dba46622466daa34723e357b0a4` |

All eight release entries passed `sha256sum --check --strict SHA256SUMS`. The refreshed template and SDK matched the canonical protocol catalog in the frozen gate. The extracted template passed its shared check, packed and installed through the release, and responded to real X11 input in the editor. The gate also repeated empty and native manifest rejection. Gate receipt `ev-20261205T094011-7edfd5`. [GUI proof](runs/author.UuMN7MIo/hello-panel.proof.png)

The CentOS 7 test mounted the extracted AppDir read-only and ran the actual `AppRun` in a fresh profile inside Docker with `--network none`. With glibc 2.17, standard system `PATH`, Python 2.7.5 and no system `python3`, package validation and installation succeeded. `/bin/sh -n` accepted the installed entrypoint. The editor reported `PLUGIN loaded id=hello-panel kind=protocol`. The live peer mapped `usr/lib/vhdl/python/bin/python3.12` directly from the AppDir, and the shipped launcher reported Python 3.12.8. The test used the installed entrypoint as shipped and supplied no interpreter shim. [CentOS 7 receipt](final-template-centos7.log)

A second clean CentOS 7 run performed `AppRun --vepk pack`, `validate`, and `install` inside the network-disabled container using the extracted template and AppDir. It had the same system Python 2.7.5 and stock `PATH`. X11 input selected **Project → Show Hello Panel** and clicked **Say Hello**. The resulting dock text changed from `Panel opened` to `Hello from VEdit`, the live peer mapped the bundled Python executable, and the editor closed normally. [Interactive CentOS 7 log](final-template-centos7-gui.log) · [Screenshot](runs/centos-author.txyoUSIj/centos-hello-panel.proof.png)

The [first CentOS 7 check](centos7-template-parity.md) records the earlier archive’s interpreter lookup failure. The [earlier verification](README.md) covers Python and Rust peer behavior, abnormal lifecycle, Scala Run and Stop, and SpinalHDL and Chisel for the unchanged AppImage and provider hashes. This refresh repeated the affected author checks locally and removed its disposable scratch.
