# VEdit `.vepk` verification

## Historical package validation and compression measurements

These runs used the `feat/plugin-system` worktree based at `b3c15c201469fc5827e540eb1c645bcfbc493508` with the package implementation in its working tree. The isolated build reused `vedit-review-native:pr52` with Ubuntu's `libarchive-dev` and `liblzma-dev`. CMake compiled the package target with GCC 15.2.0, Qt 6.10.2, libarchive 3.8.5 and liblzma 5.8.3 under `-Wall -Wextra -Wpedantic -Werror`.

```sh
cmake --build <qt-build> --target vedit-vepk
ctest --test-dir <qt-build> -R '^vedit-vepk-cli$' --output-on-failure
bash src/plugins/vepk_test.sh <qt-build>/src/plugins/vedit-vepk
```

`cli.txt` records the isolated CTest and a direct run as UID 1000. It covers reproducible bytes after touching source timestamps, intact metadata, relative JDK-style links, long PAX paths, executable permissions, XDG resolution, legacy migration, missing and cyclic dependencies, refusal to remove an in-use provider, rejected and successful atomic replacements, retention after a corrupted update, and validation without `PATH`. Traversal, external symlinks, hardlinks, missing checksums, and truncated or concatenated XZ streams are rejected. Replace and remove also refuse directories whose manifest lacks the matching plugin identity.

The compression benchmark uses a 143 MB sample from the cached Scala release archive. It retains the native Scala library and Temurin JDK modules, runtime JAR, and real relative links from the legal directory. The benchmark only replaces the sample manifest with schema 2. The full prior archive was preserved. Its disposable full-size staging was removed to free shared tmpfs for the language lane. These measurements describe the sample. Full split release artifact sizes and old-Linux AppDir execution belong to the release lane.

| Preset | Package bytes | Pack seconds | XZ decoder memory |
| --- | ---: | ---: | ---: |
| 6 | 28,055,508 | 38.07 | 9 MiB |
| 8 | 27,448,540 | 52.36 | 33 MiB |

Preset 8 saved 606,968 bytes (2.16%) on the sample and remains the default. Both archives contained one LZMA2 block with CRC64. Validation and install succeeded with `PATH` empty, and all 205 installed JDK license symlinks resolved to regular files within their package. The measured command output and hashes are in `compression.txt`.
