# VEdit Scala provider

This directory is the complete source project for the Linux x86-64 Scala provider. Copy the directory to a standalone repository and use the VEdit Plugin SDK and `vedit-vepk` from the same VEdit release. The native module requires CMake 3.25 and a C++20 compiler. The build host needs Bash, coreutils, binutils, curl, gzip and tar. Toolchain versions are pinned in `versions.env`.

```bash
bash build.sh --sdk /path/to/vedit-plugin-sdk \
  --cache /path/to/downloads --out /path/to/stage \
  --vepk /path/to/vedit-vepk
```

The first build downloads and prewarms the Scala toolchain. Pass `--payload /path/to/scala-payload` to build offline from an existing compatible prewarm. The supplied payload must carry the pinned versions in `PAYLOAD.env`. The recipe validates those pins and picks only base toolchain data from an older combined cache. To build the native module and profile reader separately, configure with `cmake -S . -B build -DVEDIT_PLUGIN_SDK=/path/to/vedit-plugin-sdk`, then run `cmake --build build`. Supply that directory with `--module build`.

The stage contains `scala/` and, when `--vepk` is present, `scala.vepk`. On a build host where the release executable needs VEdit’s private runtime, omit `--vepk` and run `AppRun --vepk pack /path/to/stage/scala /path/to/scala.vepk`. Install with `AppRun --vepk install /path/to/scala.vepk` and restart VEdit.

Run or stop a Scala project from VEdit’s Scala commands. Projects with `build.sbt` use sbt, and individual `.scala` projects use Scala CLI. The base snapshot covers sbt 1.13.1 with Scala 2.13.18, Scala CLI’s Scala 3 default, and pinned Metals and Bloop versions. Projects with extra dependency coordinates require corresponding cached artifacts. Metals’ upstream `--version` command checks for newer supported versions and can print a connection error offline before reporting its installed version.

The installed root holds immutable seeds. Each run uses versioned writable caches under `${XDG_CACHE_HOME:-$HOME/.cache}/vedit/scala`. The HDL providers use independent caches, assemble only their own recorded common files from this base, and carry their own dependency delta. Common files are checked by SHA-256 before copying.

## Additional sbt providers

An extension declares its exact Scala dependency and sets `contributions.scala.profile` in `plugin.json` to a package-relative JSON descriptor. VEdit passes the descriptor only for active dependencies of the Scala provider. The descriptor contains `schema` (`1`), `id` (the extension ID), `detect` (an array of required quoted literals in the root `build.sbt`), `seed` (the directory holding its offline sbt snapshot), and `cacheKey` (a file containing one lowercase cache key). Empty `detect` allows manual selection. Optional `commonFiles` is a SHA-256 manifest of shared files in the Scala seed, and `example` is a directory copied by `bin/scala-example`.

An optional `tool` object declares a package-relative executable `path`, an `environment` variable ending in `_PATH`, and `value` (`file` or `directory`). The sbt launcher sets that variable to the executable or its parent directory. Launchers for dynamic plugin tools should invoke `VEDIT_PLUGIN_EXEC` when supplied by VEdit. All descriptor resources must resolve inside the contributing plugin’s root.

VEdit starts the matching offline snapshot when exactly one active descriptor matches. Use `.vedit-scala-profile` containing one installed provider ID to select explicitly, including for multi-file sbt projects or projects with ambiguous markers. With no explicit ID and no matching profile, VEdit uses plain sbt. The profile paths and tool settings can change in an extension release without rebuilding Scala.
