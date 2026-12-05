# Independent VEdit plugin protocol verification

## Corrected author archives

The corrected template packed and installed on clean CentOS 7. In the same network-disabled container, the real X11 editor opened Hello Panel and **Say Hello** changed its visible text to `Hello from VEdit`. The live peer used AppDir Python 3.12.8. The [corrected release receipt](final-template-refresh.md) lists the current archive hashes, final checksum receipt, and focused GUI gate. [CentOS 7 GUI log](final-template-centos7-gui.log)

## Original full verification

**PASS** on source `0a4eff36eb049db5b085148f16aba3bd2c1cd10f` and the original Linux x86-64 candidate. All eight entries in its checksum manifest passed `sha256sum --check --strict`. The SDK and template were refreshed later and independently verified against the same AppImage. [Original release sums](../unified-plugin-candidate/pre-author-refresh.SHA256SUMS) · [Original checksum output](final-checksums.log) · [Refreshed author verification](final-template-refresh.md)

| Scope | Final observation |
| --- | --- |
| Single public API and clean author workflow | Both archives matched the canonical catalog. A fresh extracted template passed check and pack, installed through the actual release and changed the live dock from `Panel opened` to `Hello from VEdit`. The package CLI and live discovery rejected both native manifest forms and an empty manifest. The native library constructor did not run. Frozen author gate `ev-20261205T090430-abb4c2` exited 0. [Gate log](final-author.log) · [GUI](runs/author.8YQJgy6s/hello-panel.proof.png) |
| Python and Rust | The separately installed peers produced identical normalized records for the command, button, submitted input, tree child, table row, tool events, and editor actions. The editor selected `A`, replaced it with `Z`, read and replaced `😀` using UTF-16 range coordinates, rejected a stale write with `-32002`, and saved `ZΩB` only after the X11 save. [Output](final-peers.log) · [Python trace](runs/peers.zAxOwbht/protocol-python.trace.jsonl) · [Rust trace](runs/peers.zAxOwbht/protocol-rust.trace.jsonl) |
| Transport and process lifetime | The reply retained the safe integer ID `9007199254740991`. Parse, unknown-method, wrong-phase and active invalid-parameter replies used the documented error codes. Oversize, EOF and startup timeout ended their sessions. The deliberate plugin crash removed its dock and command, its own child, and a live tool and child in a separate process group. Cooperative close sent `shutdown` and cleaned its child. [Output](final-transport.log) · [Error replies](runs/transport.ZuT9q2P8/negative-errors.trace.jsonl) |
| Scala | In network-disabled CentOS 7 with glibc 2.17 and read-only AppDir and plugin binds, the GUI Run printed the test marker and a successful exit. GUI Stop cancelled a second run and terminated its live JVM. [Output](final-scala.log) · [Terminal](runs/scala.dir5bopp/scala-stop.proof.png) |
| SpinalHDL and Chisel | The GUI generated both golden outputs with each extension installed separately, then again with both extensions loaded. Each case used a fresh writable cache. [Output](final-hdl.log) |

| Verified artifact or output | SHA-256 |
| --- | --- |
| `VEdit-0.6.3-x86_64.AppImage` | `a5338d7b6f2f6546b30fea6b3278b48a3859c57d801227d0738dee7986073286` |
| `vedit-scala-1.0.0-linux-x86_64.vepk` | `546d5202e7bbf539ca56919fc30553a404217ebca271749d7b70904234c62df5` |
| `vedit-spinalhdl-1.0.0-linux-x86_64.vepk` | `f23fb5dedde832d78865560fe4897581595c6fee5abbe49fc33f28b37649e994` |
| `vedit-chisel-1.0.0-linux-x86_64.vepk` | `139ed07c32f466f6a893663c451e7dac7ad230fcc269967779d55cfbe8f14b4f` |
| `vedit-plugin-sdk-0.6.3-linux-x86_64.tar.gz` | `803375c2ffe8c753b471244d9f699d21b7795354fbe72779689d050208a4895f` |
| `vedit-plugin-template-0.6.3-linux-x86_64.tar.gz` | `4991bf6300ff20e8d34f6c0ef247e6dbf09053b897119b03640170eb7aaabf3c` |
| `Counter.v` | `ea9e003d9c4fe12d64fb33b81e4c05d89893ddaa1bc21a75186300d9c00370fd` |
| `Counter.sv` | `8aa7ac939b568822a1df70783247ea7bc70ea043951ac74c8427a53625ce8c28` |

The first HDL attempt hit sbt's Unix socket path limit in the review harness. The replay used a short, private `XDG_RUNTIME_DIR` inside the container and the same final artifacts. The published receipts replace host home and worktree paths with placeholders. The reviewer inspected all four proof screenshots, scanned the 25 text artifacts for private paths and credential patterns, and confirmed cleanup of the runtime scratch.

## Reproduce locally

Run from the `plugin-system` worktree using the artifact set produced by the delivery lane.

```sh
bash evidence/plugin-protocol-review/run-local.sh target/unified-plugin-final
```

The named `plugin-protocol-author` verification gate runs the author mode. The other modes can run separately with the same script.

```sh
VEDIT_REVIEW_MODE=author bash evidence/plugin-protocol-review/run-local.sh target/unified-plugin-final
VEDIT_REVIEW_MODE=centos-author bash evidence/plugin-protocol-review/run-local.sh target/unified-plugin-final
VEDIT_REVIEW_MODE=peers bash evidence/plugin-protocol-review/run-local.sh target/unified-plugin-final
VEDIT_REVIEW_MODE=transport bash evidence/plugin-protocol-review/run-local.sh target/unified-plugin-final
VEDIT_REVIEW_MODE=scala bash evidence/plugin-protocol-review/run-local.sh target/unified-plugin-final
```

| Mode | Observations required |
| --- | --- |
| `author` | A fresh standalone template builds and installs through the release. Both archives carry the canonical catalog. The Project command opens the template dock, and the button changes its visible text. Both native manifest forms fail packaging and discovery before opening their shared library. |
| `centos-author` | The released AppRun packs, validates, and installs the corrected template on clean, offline CentOS 7. The live X11 editor shows the updated Hello Panel text while its peer uses AppDir Python. |
| `peers` | Python and Rust package separately, install separately, and produce the same normalized trace for the same Project action, button, input, tree, table, editor and tool actions. The disk file changes only after an X11 save, and a stale expected-text write returns a conflict. |
| `transport` | Fragmented and coalesced requests preserve correlation. Parse, unknown-method, phase and invalid-parameter errors use their documented codes. An oversize frame, EOF and a startup timeout end the failed sessions. A physical crash action removes the owned command and processes. A cooperative close sends shutdown and leaves no live child. |
| `scala` | The packaged editor runs Scala offline, shows its stdout, and cancels a second run with a live JVM. SpinalHDL and Chisel generate golden RTL in separate installs and with both extensions installed. |

The runner extracts the supplied AppImage once per invocation and uses actual xcb windows under Xvfb. X11 input selects commands and operates the editor. The host needs Xvfb, a C compiler with X11 headers and libXtst, FFmpeg, Tesseract and jq. Peer staging also needs the cached Cargo dependencies. For the offline author and Scala modes, `socat` relays the local X11 socket to a cached CentOS 7 Docker container using Docker's `none` network. The AppDir is read-only in both modes. The Scala mode also mounts the installed plugins read-only, and the author mode packs and installs into its isolated writable plugin root. The runner isolates user state, removes its scratch directory on exit and saves small raw logs, JSONL traces and screenshots under `runs/`.

The offline-container setup was calibrated in CentOS 7 with glibc 2.17 against the earlier AppImage `2a0a5b9b0d369184434a9d0a202aa39912f26a6bee4e7cb8b9220b52716f42b9`. It opened the Project menu, selected and replaced a character in an actual buffer, saved to disk and closed normally. Release verification uses the AppImage and package hashes printed by each mode.
