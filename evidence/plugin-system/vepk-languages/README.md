# Scala, SpinalHDL and Chisel provider evidence

The independently rooted projects are `plugins/scala`, `plugins/spinalhdl` and `plugins/chisel`. The Scala provider supplies the native Run and Stop commands, offline Scala CLI, sbt, Metals and the JDK. It discovers HDL profile roots through the host’s active contribution lookup. Each extension contributes its own sbt project and seed. Chisel also supplies firtool.

## Build inputs and staged size

| Provider | Command | Installed tree bytes |
| --- | --- | ---: |
| Scala | `bash /src/plugins/scala/build.sh --sdk /src --payload /legacy --out /work/plugins` | 1,093,616,169 |
| SpinalHDL | `bash /src/plugins/spinalhdl/build.sh --scala /work/plugins/scala --seed /legacy/prewarm-homes/spinalhdl --out /work/plugins` | 118,923,989 |
| Chisel | `bash /src/plugins/chisel/build.sh --scala /work/plugins/scala --seed /legacy/prewarm-homes/chisel --out /work/plugins` | 144,287,353 |

The staged sizes include the final build helper and upstream license texts. The build scripts also accept fresh online prewarming. This run reused the previous release’s pinned inputs as read-only `/legacy` in a `--network none` container. Each extension reused only byte-identical selected files from the base sbt seed. The SpinalHDL seed reused 1,037 base files and Chisel reused 1,107. Per-file SHA-256 validation protects the copies into each writable profile. The staged trees had zero hardlinked files. The base carried no SpinalHDL, Chisel or firtool artifacts. The Chisel firtool binary SHA-256 was `614cf6f0ce133b83ed0b62a0aa9e21dc6a09323da6e0fcc416d760a472d146a5`.

## Standalone source and ABI

The Scala root was copied away from the source checkout and built with `cmake -S /work/extracted/source/scala -B /work/extracted/native -DVEDIT_PLUGIN_SDK=/work/extracted/sdk -DCMAKE_BUILD_TYPE=Release`. The SDK directory contained the public `include/vedit/plugin_v1.h`. CTest passed, including the original host table, rejection of a truncated table, and Chisel lookup absent and available alongside an unrelated SpinalHDL contribution. The extracted module and staged module both had SHA-256 `48cdf23e543d0a52efc0bad34dcfc6b95d4cb54705bc9783ee8f33c58f983db3`. [Build and ABI log](standalone-abi.log)

## Offline builds and RTL

`bash /src/plugins/scala/tests/offline-providers.sh <plugins-root> <mode>` ran as UID 65534 with a blank home and cache for each mode in the networkless builder. The plugin roots were read-only to the test user. Isolated install views exposed only the named provider and its declared dependency. The combined view exercised both HDL profiles using the same writable cache root.

| Mode | Observed result |
| --- | --- |
| `scala` | Scala CLI printed `SCALA-CLI-OK`, sbt printed `SCALA-SBT-OK`, and Metals reported `1.6.9`. |
| `spinalhdl` | SpinalHDL 1.15.1 compiled and emitted `rtl/Counter.v` with SHA-256 `ea9e003d9c4fe12d64fb33b81e4c05d89893ddaa1bc21a75186300d9c00370fd`. |
| `chisel` | Chisel 7.16.0 compiled and emitted `rtl/Counter.sv` with SHA-256 `8aa7ac939b568822a1df70783247ea7bc70ea043951ac74c8427a53625ce8c28`. |
| `combined` | Both HDL projects produced the same RTL hashes as the isolated runs. Each profile’s writable seed contained only its expected Scala 2.13 compiler and excluded the other HDL library. |

[Offline run log](offline.log)

This evidence covers the initial provider roots and native module. Release archive installation, GUI command dispatch and private loader mapping are verified by the release, review and runtime lanes.

## Descriptor-driven dispatch follow-up

The current Scala DSO reads active `scala.profile` resources through the host API and uses the extension’s declared markers, seed and tool paths. The Scala Run command selects a unique match, falls back to plain sbt with no match, and reports multiple matches in sorted order. A project can select a provider explicitly by storing its ID in `.vedit-scala-profile`.

- Standalone CTest passed the native ABI and launcher tests. Native host callbacks selected the actual staged SpinalHDL and Chisel descriptors and the independent `neutral-hdl` fixture, and exercised absent or escaping resources, explicit selection, nested comments and ambiguity. [Standalone tests](profile-ctest.log) [Native dispatch and staged SHA-256](profile-selection.log)
- The neutral provider declared its descriptor at `metadata/lang-profile.json`, its seed under `state/`, and its example and tool elsewhere. The same launcher resolved those locations, assembled the fixture seed into its writable cache, exposed the executable through the extension-defined `NEUTRAL_TOOL_PATH`, and refused a seed symlink escaping the extension. [Neutral launcher](profile-launcher.log)
- VEdit’s packaged CLI packed, validated and inspected the neutral contribution as a `.vepk`. The actual private AppDir runtime launcher also executed the final profile reader for both HDL descriptors. [Neutral package](profile-neutral-package.log) [Private runtime](profile-private-runtime.log)

The follow-up changed only the native Scala module, its launch and build helpers, and the extension descriptors and seed keys. The SpinalHDL and Chisel JARs, prewarmed files and the native firtool payload were preserved.

The repacked `.vepk` files passed the formal CentOS 7 offline matrix in evidence record `ev-20261205T045413-b4876d`. An independent xcb run of the same AppImage clicked the editor’s Run command to start Scala JVM PID 140 and clicked Stop to terminate it. Separate installs of SpinalHDL and Chisel each produced the same `Counter.v` and `Counter.sv` hashes recorded in the offline matrix through the editor’s Run command. [Final GUI log](final-gui-languages.log)
