# Scala and HDL provider migration

The Scala package starts `bin/vedit-scala` over JSON-RPC v1. It registers Run and Stop, queries the current editor project, discovers installed `scala.profile` contributions, and starts or cancels its own host tool job. SpinalHDL and Chisel each supply a resource manifest and their own offline dependency seed.

## Standalone executable and offline stage

```bash
cmake -S plugins/scala -B target/scala-protocol-standalone -DCMAKE_BUILD_TYPE=Release
cmake --build target/scala-protocol-standalone --parallel 3
ctest --test-dir target/scala-protocol-standalone --output-on-failure
mkdir target/scala-protocol-stage
docker run --rm --network none -v "$PWD:/work" -w /work \
  vedit-qt6-build:vepk-candidate-20261205 \
  bash packaging/plugins/stage-reused.sh target/vepk-final-20261205 target/scala-protocol-stage
```

Both CTests passed on the host and inside the build image. They exercised the line protocol, Run and Stop through the service methods, numerical and string request IDs, cancellation while waiting for a job ID, stale tool events, base Scala, a separately supplied profile, rejection of a descriptor outside its package root, and the offline launcher parser. The stage builder verified the original archive checksums, compiled both x86-64 executables, and staged the three providers without contacting Maven. [Staging log](scala-stage.log)

The staged `bin/vedit-scala` SHA-256 is `ccd0190a22ffa8161cf3d6da293cd373d2333516269ac81fa54ddf81eee907db`. The staged profile reader SHA-256 is `071aa7a299b5ec4c399feb78209ff817b15fbff25a4ab8752ee5956f5a096c66`.

## Offline launcher and payload test

The CentOS 7 container used the read-only staged roots and the previous release's extracted private runtime helper. `docker run --network none` isolated the tool executions. The running x86-64 userspace reported glibc 2.17. The private launcher executed the Scala peer and returned the expected JSON-RPC shutdown response.

`plugins/scala/tests/offline-providers.sh` passed in all four modes with fresh user caches. The Scala-only mode ran Scala CLI, sbt and Metals. Separate SpinalHDL and Chisel modes generated their respective RTL. The combined mode used the same co-installed stage and matched both RTL hashes. [Offline launcher log](scala-staged-offline-centos7.log)

| Output | SHA-256 |
| --- | --- |
| SpinalHDL `rtl/Counter.v` | `ea9e003d9c4fe12d64fb33b81e4c05d89893ddaa1bc21a75186300d9c00370fd` |
| Chisel `rtl/Counter.sv` | `8aa7ac939b568822a1df70783247ea7bc70ea043951ac74c8427a53625ce8c28` |
