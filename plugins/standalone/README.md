# VEdit plugin template

Build Linux x86_64 `.vepk` packages for an independent C++ or Rust plugin. The two starters use the same VEdit C ABI and register commands in the editor's Project menu.

## Build and check

Get the matching `vedit-plugin-sdk-<version>-linux-x86_64.tar.gz` and VEdit release from the same release as this template. Verify the downloaded files with that release's `SHA256SUMS`.

From the extracted template directory, run the following. Local builds use CMake 3.16+, a C++17 compiler, and Rust/Cargo 1.85+ with the Linux x86_64 target. The C++ example only uses the VEdit header. The Rust example uses the SDK crate in the extracted SDK and builds offline.

```bash
version=0.6.3
tar -xzf "/path/to/vedit-plugin-sdk-$version-linux-x86_64.tar.gz"
bash build.sh check
```

`check` builds both sample libraries and loads them through the SDK's ABI fixture. The fixture exercises the exported descriptor, commands, panels and resource callbacks using both the original host prefix and the extended resource table. In the editor, both sample commands list any `panel.help` files contributed by active direct dependents. The staged plugin directories are `dist/stage/cpp-panel` and `dist/stage/rust-panel`.

## Package and install

Use an extracted VEdit AppDir from the same release. For an AppImage, run `./VEdit-<version>-x86_64.AppImage --appimage-extract` from a writable directory to create `squashfs-root`. The tarball release already includes `AppRun` in its top-level application directory.

```bash
bash build.sh pack /absolute/path/to/AppDir
/absolute/path/to/AppDir/AppRun --vepk install dist/packages/cpp-panel.vepk
/absolute/path/to/AppDir/AppRun --vepk install dist/packages/rust-panel.vepk
/absolute/path/to/AppDir/AppRun
```

`pack` checks each `.vepk` with the release's installer, then prints the exact validated manifest. Close VEdit before installing or replacing packages. In VEdit, use **Project → Show C++ Panel** and **Project → Show Rust Panel** to open the two docks. The Rust panel also has an **Acknowledge** button and a text input that submits with Enter. Use `AppRun --vepk remove cpp-panel` and `AppRun --vepk remove rust-panel` to uninstall.

## Verify in Docker

From the extracted template directory, supply the SDK archive and a locally downloaded executable AppImage or extracted AppDir. Docker builds the developer image from the digest-pinned Ubuntu base in `Dockerfile` and installs build and X11 test tools from Ubuntu's signed package repositories. On CI, cache the resulting developer image by digest and set `VEDIT_PLUGIN_DEV_IMAGE` to use a local image with the same tools. With that override, the script uses the local image and performs no pull or build.

```bash
bash docker-test.sh "/absolute/path/to/vedit-plugin-sdk-$version-linux-x86_64.tar.gz" \
    "/absolute/path/to/VEdit-$version-x86_64.AppImage"
```

Docker mounts only this template, the SDK archive, and the release input, all read-only. A fresh checkout and XDG install state are created in container tmpfs. The test uses `--network none` and a read-only container filesystem. It builds both languages, checks the ABI and package manifests, installs both packages, and starts the packaged editor under Xvfb using the xcb backend. X11 input opens both docks and clicks the Rust button. Screen text confirms the command and button callbacks. Use `--build-only` as the second argument to exercise the compiler and ABI fixture without a release input.

## Start your own plugin

Keep the sample for your language and give the plugin a unique ID in both `plugin.json` and the exported ABI descriptor. Keep the package root directory name equal to that ID. Adjust the library target, manifest `library`, and staging in `build.sh` together. The combined ABI fixture and native GUI driver test these two starters. When you turn a starter into a product, update those checks to cover its own commands and panels. Read `vedit-plugin-sdk/docs/PLUGIN_API.md` for ABI ownership and lifecycle, optional Qt panels, `.vepk` metadata and subprocess runtime behavior.
