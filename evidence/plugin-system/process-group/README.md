# Plugin process group cleanup

Before the repair, a real fixture plugin started a wrapper that spawned a same-group child and exited with status 19. The host reported status 19, and the child was still alive. The first fixture also exposed an output assertion that searched one physical terminal row at a time. A subsequent diagnostic read found `wrapper e` at the end of one row and `xited` at the beginning of the next, so the final assertion accounts for terminal wrapping. [Reproduction log](before.log)

Each run now reserves its process group with a host-owned child. The wrapper joins that group. The host signals the group before reaping its reserved leader, so cleanup after wrapper exit does not use a released process or group ID. The test covers wrapper exit, cancellation of a running wrapper and shutdown with a live wrapper. It also checks that another plugin's concurrent child stays alive during the first plugin's exit and cancellation. The boundary is the assigned process group. A tool that creates its own process group or session falls outside that boundary.

Four targeted CTests passed with `ctest --test-dir /out/gui/qt -V -R '^(vedit-plugin-host-tests|vedit-plugin-native-panel-tests|vedit-app-shell-selftest|vedit-app-ffi-abi-selftest)$'`. The host integration test also passed under Xvfb with the xcb platform. Both runs confirmed status 19, stdout from the exiting wrapper, and cleanup of its same-group child. [CTest log](ctest.log) · [xcb log](xcb.log)

The final tested Qt Release application has SHA-256 `bdc350444ef17585221187a1cbe38ffcfbad7e2df0bbba0ebc9724b687d702cf`. The Scala plugin hash stayed the same. [Hashes](sha256.txt)
