# Provider retirement packaging checks

These local checks ran on the `feat/plugin-system` worktree at base `48886083d1432654fa88f04d91e72cb365c5f8a2` with the provider-retirement changes applied. The SDK archive digests identify the two archives from the packaging check below. The full editor and final release-archive build has a separate verification record.

| Check | Result | Evidence |
|---|---|---|
| `bash scripts/ci/check-release-assets.sh` | Accepted the five expected packages and `SHA256SUMS`. Rejected a wrong filename with a valid checksum, a checksummed extra archive, a duplicate checksum line and altered bytes. | [Release checks](release-checks.log) |
| `bash -n` on changed shell scripts, YAML workflow graph and `git diff --check` | Passed. The reusable workflow exposes one packaging input and the packaging job returns six artifact IDs. | [Release checks](release-checks.log) |
| `cmake --build /tmp/vepk-build --parallel 2` and `ctest --test-dir /tmp/vepk-build --output-on-failure -V` | Both `.vepk` tests passed after compiling `src/plugins` in the local `vedit-qt6-build:vepk-candidate-20261205` image with networking disabled. The CLI test includes the renamed dependency and archive fixtures. | [Package manager CTest](vepk-ctest.log) |
| Two `bash scripts/package-plugin-sdk.sh 0.6.3 OUTPUT_DIRECTORY` runs and the extracted SDK protocol checker against the extracted template peer | The archives were byte-identical on repeat and the SDK checker passed the protocol round trip. | [SDK protocol log](sdk-protocol.log) |
