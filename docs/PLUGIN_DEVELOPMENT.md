# Develop and verify a VEdit plugin

VEdit releases for Linux x86_64 publish `vedit-plugin-sdk-<version>-linux-x86_64.tar.gz` and `vedit-plugin-template-<version>-linux-x86_64.tar.gz` alongside the editor. The SDK includes the canonical C ABI header, the dependency-free Rust bindings, the ABI fixture and the API reference. Match the versions of the SDK, template and editor and verify the downloads against the release's `SHA256SUMS`.

## Start from an empty directory

Extract the template and SDK into a new directory outside the VEdit checkout. Keep the SDK at `vedit-plugin-template/vedit-plugin-sdk` for the provided Cargo manifest and CMake defaults. `build.sh check` uses the local CMake, C++17 and Rust tools, and Cargo builds without network access.

```bash
version=0.6.3
mkdir my-vedit-plugin
cd my-vedit-plugin
tar -xzf "/path/to/vedit-plugin-template-$version-linux-x86_64.tar.gz"
tar -xzf "/path/to/vedit-plugin-sdk-$version-linux-x86_64.tar.gz" -C vedit-plugin-template
cd vedit-plugin-template
bash build.sh check
```

Use an extracted AppDir as the argument to `bash build.sh pack /absolute/path/to/AppDir`. The output directory `dist/packages` contains the `cpp-panel.vepk` and `rust-panel.vepk` samples. The command validates their manifests with the actual release's `AppRun --vepk`. See the template README for installation, running the two commands in VEdit and adapting either starter to a new plugin ID.

To build, pack, install and run without a local compiler, use Docker with the downloaded release input. Test execution has no network. The template, SDK and editor inputs are mounted read-only, and compilation, extraction and installation take place in a fresh tmpfs. The native xcb editor opens both plugin docks and reports a Rust button click. The template's Dockerfile pins the Ubuntu base by digest and uses signed Ubuntu package sources. Set `VEDIT_PLUGIN_DEV_IMAGE` to a local image built from that recipe when CI has a preloaded image.

```bash
bash docker-test.sh "/path/to/vedit-plugin-sdk-$version-linux-x86_64.tar.gz" \
    "/path/to/VEdit-$version-x86_64.AppImage"
```

Mark a downloaded AppImage executable before passing it to the script. An extracted AppDir is also a valid input. Pass `--build-only` in place of the editor input when checking a change without a release artifact. For a local SDK and template release build from the VEdit checkout, run `bash scripts/package-plugin-sdk.sh <version> <output-directory>`.

## Move a language provider to its own repository

Export the tracked files from each provider directory into a separate checkout. From the VEdit checkout at the desired revision, the following command creates three directories with each provider's files at its root.

```bash
provider_root=/absolute/path/to/independent-providers
for provider in scala spinalhdl chisel; do
    mkdir -p "$provider_root/$provider"
    git archive "HEAD:plugins/$provider" | tar -x -C "$provider_root/$provider"
done
```

Each provider uses its own `build.sh`, manifest and payload. The editor AppDir's `AppRun --vepk` can provide the packaging command through a wrapper on your `PATH`.

```bash
#!/usr/bin/env bash
exec /absolute/path/to/AppDir/AppRun --vepk "$@"
```

Name the wrapper `vedit-vepk`, make it executable and add its directory to `PATH`. Provide its absolute path or use the native `vedit-vepk` executable from a compatible VEdit build. The commands below assume a verified Scala payload and previously prepared profile caches are available at the paths shown. Supply the payload and profile paths for offline builds.

| Provider checkout | Command from its root |
| --- | --- |
| `plugins/scala` | `bash build.sh --sdk /path/to/vedit-plugin-sdk --vepk /path/to/vedit-vepk --out /path/to/output --payload /path/to/scala-payload` |
| `plugins/spinalhdl` | `bash build.sh --scala /path/to/output/scala --vepk /path/to/vedit-vepk --out /path/to/output --seed /path/to/spinalhdl-seed` |
| `plugins/chisel` | `bash build.sh --scala /path/to/output/scala --vepk /path/to/vedit-vepk --out /path/to/output --seed /path/to/chisel-seed` |

Build and install Scala first. The staged Scala directory supplies the exact-version dependency for each extension. Install either extension or both with the same `vedit-vepk install` command. See the provider-specific READMEs for payload preparation and the references for [package semantics](PLUGIN_PACKAGE.md) and the [native API](PLUGIN_API.md).
