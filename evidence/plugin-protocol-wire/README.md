# Plugin protocol contract checks

The catalog and fixtures were tested as worktree changes on `feat/plugin-system` at base `9bbe082`. The checks cover the wire contract and the Qt catalog validator. Packaged VEdit integration is the separate T7 acceptance task.

Run the shared peer check with both staged executables. See [fixture staging](../../tests/plugin-protocol/README.md) for the exact commands. The observed [peer output](peer.log) covers version negotiation, invalid version rejection with CRLF, framing across UTF-8 boundaries, coalesced events, out-of-order errors with overlapping sender IDs, frame limits, command-to-dock update and show, guarded UTF-16 edit recovery, and shutdown. The same Rust crate passed `cargo +stable clippy --offline --locked --manifest-path tests/plugin-protocol/Cargo.toml -- -D warnings` with the staged `cargo/` as its target directory.

The C++ validator compiled in the cached `vedit-qt6-build:vepk-candidate-20261205` image with networking disabled, a read-only bind of `protocol/`, and a 128 MiB `/tmp` tmpfs. A minimal CMake project enabled testing, found Qt6 Core and called `add_subdirectory(/protocol plugin-wire)`. `cmake --build /tmp/build -j 2` and `ctest --test-dir /tmp/build --output-on-failure` passed. [Qt CTest output](qt-catalog.log)

The three local fixture build directories used about 167 MiB combined and were removed after testing. The Docker run used `--rm` and a tmpfs build directory.
