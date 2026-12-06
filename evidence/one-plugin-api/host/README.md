# Executable plugin host verification

The tests use the shared Qt6 build at `target/qt6-build`. The package CLI regression exercises archive creation and installation through the same manifest parser used by editor discovery. The editor host test uses real subprocesses and the normal `PluginHost` discovery path in an offscreen application shell.

| Check | Command | Evidence |
| --- | --- | --- |
| Package format and executable validation | `bash src/plugins/vepk_test.sh "$PWD/target/qt6-build/src/plugins/vedit-vepk"` | [vepk.log](vepk.log) |
| Embedded protocol catalog | `target/qt6-build/src/app/plugin-wire/vedit-plugin-wire-catalog-test` | [wire.log](wire.log) |
| Real endpoint lifecycle | `QT_QPA_PLATFORM=offscreen target/qt6-build/src/app/vedit-plugin-host-tests "$PWD/target/qt6-build/src/app/vedit-plugin-endpoint-fixture"` | [endpoint.log](endpoint.log) |
| Installed package via normal editor startup and the pinned image's loader | `vedit-app --state-dir <fresh-state> --hold 450` in `vedit-qt6-build:vepk-candidate-20261205`, with `VEDIT_PLUGIN_EXEC` using the built launcher | [product-launcher.log](product-launcher.log) |
| Installed package via the extracted AppImage's private runtime | `bash evidence/one-plugin-api/host/apprun-smoke.sh packaging/runtime/out/centos7-appdir target/qt6-build/src/app/vedit-plugin-endpoint-fixture` | [apprun.log](apprun.log) |

The package check covers reproducible archives, contained symbolic links, executable mode preservation, missing execute permission, absolute entrypoint rejection, native-field rejection, dependencies, and install, replace, and remove operations. The real endpoint check passed 13 assertions covering concurrent activation, fragmented frames, error replies, registration rollback, dependency suppression, initial resource visibility, crash and stdout EOF cleanup, process-group shutdown, frame size, duplicate in-flight IDs, and outgoing backpressure. Both product runs confirmed that the installed `.vepk` received `shutdown` and its SIGTERM-resistant descendant stopped.

The shared build's initial binary fingerprints and source checkout HEAD are recorded in [binaries.sha256](binaries.sha256). The packaged run records the distinct AppDir fingerprints in its log.

## Final manifest and lifecycle regressions

| Check | Result |
| --- | --- |
| New empty-package check against the previous package CLI | Reproduced the acceptance of a manifest with neither an entrypoint nor contributions. [manifest-red.log](manifest-red.log) |
| Archive and install checks against the rebuilt CLI | `bash src/plugins/vepk_test.sh "$PWD/target/qt6-build/src/plugins/vedit-vepk"` passed. Pack, validate, and install reject absent, empty, and recursively empty resource declarations. A real nested resource and executable packages pass. [vepk-final.log](vepk-final.log) |
| Rebuilt offscreen host test | Passed all 15 assertions. Startup rejects all three empty declarations and skips their dependants. The endpoint closes inside a nested service callback, defers retirement until it returns, and discards the late completion. [endpoint-final.log](endpoint-final.log) |
| Draft 2020-12 manifest schema | Ajv 8.20 accepted the three production manifests, a nested resource with empty siblings, and an executable with an empty contribution object. It rejected all three empty declarations and an invalid entrypoint even with a resource present. [manifest-catalog.log](manifest-catalog.log) |
