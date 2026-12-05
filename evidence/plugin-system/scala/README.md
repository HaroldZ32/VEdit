# Scala native provider verification

The tests ran in the `feat/plugin-system` worktree based on `151d0af`. The standalone build uses CMake and a C++20 compiler.

## SDK host table compatibility

```bash
cmake -S plugins/scala -B target/scala-provider-T11/build -DCMAKE_BUILD_TYPE=Release
cmake --build target/scala-provider-T11/build --target vedit-scala-abi-test
ctest --test-dir target/scala-provider-T11/build -V -R '^vedit-scala-core-abi$'
```

The test loads the compiled DSO. It allocates an original-size v1 table and confirms command registration and a later output callback. A table one byte shorter is refused before registration, and an extended table still starts. The test failed before the size check was corrected and passed afterward in both standalone and product builds. [Before](t11-before.log) · [After](t11-after.log) · [Product build](t11-product-build.log)

## Root CTest inventory

The base build exposes `vedit_scala` as an explicit target. Configure `plugins/scala` directly to run its ABI test. The previous root configuration listed 113 tests including that Scala test. A fresh root configuration lists 112 tests and keeps the optional module target available. [Root inventory](t13-root.log)

```bash
# Run in the product build container with the existing Rust service library.
cmake -G Ninja -S /project/.mpd/worktrees/plugin-system -B /out/t13-standalone-root \
  -DCMAKE_BUILD_TYPE=Release -DVEDIT_USE_HOST_DEPS=ON -DVEDIT_BUILD_FILETREE_TESTS=OFF \
  -DVEDIT_RUST_FFI_INCLUDE=/out/rust-source/crates/vd-ffi/include \
  -DVEDIT_RUST_FFI_LIB=/out/rust/release/libvd_ffi.a
ctest --test-dir /out/t13-standalone-root -N
cmake --build /out/t13-standalone-root --target help
```

The standalone ABI test still passes. The module built after the registration change has the same SHA-256 as the module in the release archive. [Standalone test](t13-standalone.log) · [Checksums](t13-module-sha256.log)

## Offline project runs

```bash
bash evidence/plugin-system/scala/reproduce-offline.sh \
  ../../../packaging/runtime/out/scala-payload vedit-review-native:pr52
```

The reproduction script takes a prewarmed payload and a cached Docker image. It builds the provider, compiles the ABI test host, and invokes the module with Scala CLI and sbt projects in paths containing spaces. It uses the package launchers, disables networking, mounts the module and payload read-only, and verifies that both caches appear under writable `XDG_CACHE_HOME`. The sbt project includes `project.scala` to verify that `build.sbt` takes precedence. The run also covers cancelling through the host callback, duplicate Run, Stop without an active run, and explicit errors for unsupported projects or missing tools. The harness calls the SDK directly. Qt action, terminal, and descendant-process coverage belongs to the product integration tests. [Original run](t4-offline.log) · [Run after the fix](t11-offline.log)

## Release archive member

```bash
docker exec --user 0 vedit-plugin-build-151d0af tar --occurrence=1 -xOzf \
  /out/package-scala/final-release/vedit-scala-plugin-0.6.3-linux-x86_64.tar.gz \
  scala/libvedit_scala.so | sha256sum
sha256sum target/scala-provider-T11/build/libvedit_scala.so
```

Both commands returned SHA-256 `8105f6bce45f453b8ab95b9cbd82e487a5b4843bacdf932f9c7c553520940a65`. The archive contains the same DSO that passed the compatibility and offline tests. The SpinalHDL and Chisel sample runs are covered by packaging verification. [Archive member check](t11-archive-member.log)
