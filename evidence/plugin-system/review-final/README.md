# Independent native plugin release verification

**T6 verdict: PASS**, recorded as `rec-20261205T033958-0df388`. Source `8bf50ed76ef89c406480e92d8c2ac433c36f5991` on `feat/plugin-system`. Application SHA-256 `bdc350444ef17585221187a1cbe38ffcfbad7e2df0bbba0ebc9724b687d702cf`. Standalone Scala module SHA-256 `8105f6bce45f453b8ab95b9cbd82e487a5b4843bacdf932f9c7c553520940a65`.

## Host, editor and ABI

- The frozen `plugin-worktree-tests` gate ran its `docker exec` CTest command against the plugin worktree and passed **5/5**. It covered syntax startup, the Rust C ABI, the application shell, the plugin host and native panels. The gate record is `ev-20261205T033542-a534f6`. The separate Scala core ABI test accepted the original and extended host tables and rejected a truncated table. [Scala ABI log](scala-core-abi.log)
- Real X11 input on the repaired application opened the native two-column hierarchy, selected `u_uart`, and invoked the C++ and Rust portable dock commands in the same window. On normal close the trace was `factory → show → select-u_uart → widget-destroy → stop → unload`. Both native registration failure paths produced `factory → widget-destroy → stop → unload`, rejected the failed plugin, and kept the portable plugins available. [Interaction and rollback log](repaired-native-gui.log), [tree selection](repaired-uart-selected.png), [three docks](repaired-native-and-portable.png)
- The independent portable preflight exercised both commands, the Rust button and input, active-file notification and an actual save. It also verified the empty-install case, duplicate handling, rejection of a library outside its plugin directory and refusal to use a relative install root. The integrated gate repeated plugin host coverage on the repaired build. The actual packaged host separately loaded the C++, Rust and native Qt fixtures and exited with the expected native destruction order. [Preflight](../review-preflight/README.md), [packaged plugin ABI](rebuilt-packaged-plugin-abi.log)
- The previous candidate leaked a live same-group child after the wrapper and editor exited. The same test against the repaired binary observed no live child after either exit. The test container's PID 1 retained a non-running zombie at both samples. The final packaged Scala Stop test also removed the live Java descendant. [Before](process-cleanup-before.log), [after](process-cleanup-after.log), [packaged Scala runtime](rebuilt-scala-gui.log)

## Release artifacts

| Artifact | Bytes | SHA-256 |
| --- | ---: | --- |
| `VEdit-0.6.3-x86_64.AppImage` | 170,732,024 | `82747eca15f256f5fd59664c8154f3edcd3bc6fec5102f03c67b946fbb78eaac` |
| `VEdit-0.6.3-x86_64.run` | 207,942,375 | `bfb7a8c3c511ee3c6fdb4769212cfd1d1f96a3d31f2e52fb996275cc64250e5e` |
| `vedit-0.6.3-linux-x86_64.tar.gz` | 207,941,076 | `931601fa72531d412adeb48fe43a56589f548bebf770ce1a3e718b6beb313bf8` |
| `vedit-scala-plugin-0.6.3-linux-x86_64.tar.gz` | 1,254,729,869 | `8e807a6a9b1e0b6a3cce9791e8e0b0ebf42f4f8e1f420fa843398eed65efe38c` |

- All four archived files matched the release checksum receipt. Each base archive extracted to the pinned application, carried the expected HDL tools, excluded Scala and launched in a network-disabled CentOS 7 container with glibc 2.17. The AppImage used extract-and-run. Packaged slang, slang-server and GHDL also returned their versions. An initial combined replay failed at the `.run` launch with a 2 GiB scratch mount. The `.run` passed alone and the complete replay passed with 3 GiB scratch. [Checksums](../packaging-final-SHA256SUMS), [complete replay](rebuilt-package-formats-rerun.log)
- The Scala archive had 10,505 entries under `scala/`, the expected native module, the documented license, notice, Temurin source reference and dependency records. The documented staged install loaded Scala in a user data directory while the AppDir was mounted read-only. The same editor started before the install and after the plugin directory was moved out. [Install and removal](rebuilt-scala-install.log)
- The actual packaged xcb editor ran Scala CLI offline with the application and installed-plugin mounts read-only. Run produced `VEDIT_FINAL_SCALA_OK` and exit code 0 in the terminal. The second run produced `VEDIT_FINAL_SCALA_WAITING`; Stop reported cancellation and removed the live Java descendant. [Runtime log](rebuilt-scala-gui.log), [successful run](packaged-scala-run.png), [cancellation](packaged-scala-stop.png)

## Coverage limits

Package verification used local Linux x86-64 containers. It covered AppImage extract-and-run, the installed tarball and the self-extracting launcher. The run did not exercise FUSE, remote release publication, all project CTests, or a Rust-authored native Qt bridge. The native Qt fixture was C++, and the Rust example exercised the portable controls. The packaged GUI replay used Scala CLI. The Scala implementation and packaging lanes separately exercised sbt and the prewarmed SpinalHDL and Chisel examples with networking disabled.
