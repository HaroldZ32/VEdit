# Standalone plugin SDK and template evidence

The SDK release archive contains the canonical VEdit C header and Rust bindings, the ABI fixture and the developer references. The separate template archive contains both starters and the standalone build, packaging and Docker commands. The template needs only the SDK archive and a VEdit release input for its full smoke test.

## Reproduce

Run from the VEdit checkout to create the two release inputs. The commands that follow use a fresh directory and only the resulting archives and AppImage.

```bash
version=0.6.3
release=/absolute/path/to/release-inputs
checkout=/absolute/path/to/new-plugin-checkout
bash scripts/package-plugin-sdk.sh "$version" "$release"
mkdir -p "$checkout"
tar -xzf "$release/vedit-plugin-template-$version-linux-x86_64.tar.gz" -C "$checkout"
bash "$checkout/vedit-plugin-template/docker-test.sh" \
    "$release/vedit-plugin-sdk-$version-linux-x86_64.tar.gz" \
    "$release/VEdit-$version-x86_64.AppImage"
```

The developer wrapper sets `--network none`, `--read-only` and read-only bind mounts for the extracted template, SDK and release input. The container expands the checkout under `/tmp/project` and installs the two `.vepk` files into an empty XDG root. The commands need no VEdit repository mount.

## Observations

| Check | Observation | Evidence |
| --- | --- | --- |
| Reproduce release archives | Two invocations produced byte-identical archives. The inventory lists the included SDK and template files. | [Archives](archives.log) |
| Offline standalone compiler and ABI | GCC 15.2 and Cargo 1.99 compiled the two starters, and the ABI fixture reported `cpp-panel PASS` and `rust-panel PASS`. | [Build-only Docker log](docker-build-only.log) |
| Package validation and installation | The release's `AppRun --vepk` packed, validated, inspected and installed both schema 2 packages. VEdit loaded `cpp-panel` and `rust-panel` from the isolated install root. | [Native Docker log](docker-native.log) |
| Native editor interaction | X11 input invoked the C++ and Rust Project commands and clicked the Rust dock's Acknowledge button. Screen text in each dock confirmed the callbacks. VEdit exited successfully after Ctrl+Q. | [Native Docker log](docker-native.log) |
| Packaged editor input | AppImage SHA-256 `596572739867cba1d2f54e0609f391ea911edc9a398fbadc6971f54744f4415e`. The extracted `bin/vd-app` SHA-256 was `b6a3bdc4f616217f57ba014c6e056cc2273a832ac889f74f51043def1ddde5f1`. | [Native Docker log](docker-native.log) |

The GUI driver scopes OCR matches to the corresponding dock so punctuation recognition and text echoed in the terminal cannot stand in for a dock result. The earlier candidate run showed the C++ label and its command text as separate OCR results. [Earlier OCR output](docker-native-ocr-before.log).

The author run uses Docker image `sha256:ac2503666e107dd58b61bca71f1eff9c3729524aff319790d388792e2ac855f7`, built from the locally cached Ubuntu 26.04 verification image by installing ImageMagick, Tesseract and xdotool from Ubuntu. Buildx's activity file is outside the workspace-writable sandbox. The extracted wrapper's `VEDIT_PLUGIN_DEV_IMAGE` option allowed testing with the preloaded image.

## Resource enumeration follow-up

The rebuilt SDK and template each reproduced byte for byte. A fresh extracted checkout ran `docker-test.sh SDK --build-only` with the same image, network disabled and all inputs mounted read-only. The SDK fixture loaded both shared libraries from the extracted template. It checked a resource callback with a contributor ID, root and path, then checked that a host advertising only its v1 core prefix never invokes the same populated resource slot. Both `cpp-panel resources PASS` and `rust-panel resources PASS` were observed. [Docker ABI log](docker-resource-abi.log) · [Archive inventory and digests](resource-archives.log).

The Rust tests exercised physically short core and Qt-only tables, a truncated resource tail, a null resource slot, multiple borrowed records, an empty success, host refusal and a visitor panic. The compile-fail test rejects saving a borrowed path outside its visitor. All four SDK unit tests, the compile-fail doctest, formatting, and workspace Clippy passed. Miri was unavailable in the installed toolchains. All four SDK unit tests also passed under AddressSanitizer. [Tests](rust-resources.log) · [Clippy](rust-resources-clippy.log) · [AddressSanitizer](rust-resources-asan.log).
