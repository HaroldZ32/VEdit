# VEdit 0.6.1 local release candidate

| Source | Value |
| --- | --- |
| Release branch | `release/0.6.1` |
| Tested commit | `02953759600b9538fd8f5286e7becbbb22b67744` |
| Tested tree | `3866579a28a1b37a19a7f5b5403e23611a8aa28b` |
| Prior local candidate | `5a4430cd6c2558cf46580763e81cef025861983e` |
| Previous public tag | `v0.6.0` at `f1f8e5222ba8671bb74481f6f47e089dac919512` |
| Commit time and package epoch | `2026-12-03T03:29:00+08:00`, `SOURCE_DATE_EPOCH=1796239740` |

This candidate includes the Git index contention fix. It gives background Git read children `GIT_OPTIONAL_LOCKS=0` after resolving the host environment and keeps ordinary locking for write commands. This check uses the frozen source tree and packages rebuilt from its Rust FFI and Qt application. The worktree’s tracked files and index matched the tested commit at the start. [Git index contention repair](../git-index-lock-fix/README.md) · [0.6.1 release notes](../../../docs/releases/0.6.1.md) · [Release documentation review](../documentation.md)

The build uses the pinned Rust/CentOS image `sha256:0798e93a6d3026424dfcda486014462298474a3e773e448e31856028f921a0e0` and Qt6 build image `sha256:21b17947963ee00e16e71fcdd20b4bbb051ab9ad28b988035b12262d8263790b`. Compared with the prior local candidate, the packaging recipes, third-party notices, tool pins, syntax definitions and public screenshot fixture are identical. The build reuses previously checksum-verified Slang, Verible, F2, VHDL and prewarmed Scala inputs. [Third-party notices](../../../THIRD_PARTY_NOTICES.md)

## Source gates

| Command or check | Result on the tested commit |
| --- | --- |
| `bash scripts/gates.sh` in the pinned Rust image | Dependency policy, rustfmt, Clippy and 892 Rust tests passed. Four opt-in large fixture tests remained ignored. The test process used the pinned Slang Server through the verified packaged loader. |
| `bash scripts/build-qt.sh --rust-only` | Built the release C ABI library, passed all 284 service tests and verified the generated C header and GTK-free dependency tree. |
| `bash scripts/build-qt-in-container.sh --tests` in the pinned Qt image | Completed the Qt rebuild, 107 CTests, xcb/llvmpipe window smoke and 20 C ABI fixture checks. The build mounted Git worktree metadata read-only to embed the final commit. The real Slang build-context test ran all 11 assertions. |
| `bash build/gates/docs.sh` and `bash scripts/ci-qt6.sh version` | Documentation and release references passed. The workspace version was `0.6.1`. |
| `bash build/gates/lrelease.sh` in the pinned Qt image | 1,947 finished translations, zero unfinished and zero untranslated. |

The Git runner regression passed with Git 2.53.0 and SVN 1.14.5 on bash, csh, tcsh, fish and dash. The test process left `GIT_OPTIONAL_LOCKS` unset. Inside the fixture, the imported setting was `1`; reads had to receive `0` and the write had to retain `1`. Supplementary runs also exercised true Qt6 header compilation, SVN write and comparison, Git worktrees, user execute permission and the real csh/tcsh capture paths skipped by the CentOS workspace gate. The four intentionally ignored Rust tests require 1,176-file catalog, depth-limit and diagnostic-flood fixtures.

Qt harness limits were the same class as the prior run. Software xcb replay covered directional editor focus with 108 passing checks. Unprivileged search covered the unreadable cases with 176 passing checks and zero skips. Two offscreen diagnostics harnesses skipped their explicit lint branch when the file set failed to arrive; the final native application completed the manual action on the public fixture. The module-closure integration CTest and Rust `build_context_no_filelist` tests covered checks delegated by narrower diagnostics harnesses. The pinned Qt image lacked Breeze and Oxygen styles, the standalone edit-core target lacked C ABI hooks, and the catalog harness did not request a screenshot. [Selected test output](checks.txt)

## Version and pictured workbench

The rebuilt Qt executable SHA-256 was `4eb410975d4773c619087878ad1f34a1f7f898217f4236fe57e92903200b67c3`. `--version` returned `vedit-app 0.6.1`. In the same executable, **帮助 → 关于 VEdit** showed `版本 0.6.1`. The 412 × 287 RGB About capture SHA-256 was `443aee618507def7fad3732db6f7ae340875ab9b04ec3b39d7ab6718300e0e47`. [About](about.png)

The pinned Qt image used xcb, Xvfb at 96 DPI, Noto CJK, Simplified Chinese and the public `signal_trace` example in an isolated profile. The matching 1440 × 900 RGB view had `sources.f`, `top.sv` active beside `leaf.sv`, the Project and Files docks, the `u0`/`u1`/`io0` instances, `clk`/`a`/`b` ports and the active-file warnings. The capture SHA-256 was `c7ea0410e30f2c95da6b3e341e8a7ae957612d39fcb483e1a55d1e3574a0a5dc`. The comparison against the 0.6.0-attributed README image found 2,410 changed pixels out of 1,296,000 (0.19%), including timing, memory and small focus and scrollbar differences. The pictured controls and fixture content agree. Source Control and signal trace result panels lie outside the reference frame. [Candidate workbench](workbench.png) · [README reference](../../../docs/images/vedit-workbench.png)

The final application’s **项目 → 检查工程** action recorded a manual Slang run and finished all three public fixture files with zero errors. The native xcb VCS selfcheck passed all 722 assertions, including folder-scoped rows, cancel preserving the index, a commit including both staged files and the outside-folder conflict controls. Its process left `GIT_OPTIONAL_LOCKS` unset. The offscreen VCS CTest passed the five headless credential assertions, which the xcb replay skips. The first supplementary xcb command exited 2 and printed usage because it omitted `--selfcheck`; the corrected invocation passed.

## Local release packages

`bash packaging/runtime/build.sh` completed at `2026-12-03T03:45:53+08:00`. A separate replay ran `sha256sum --check --strict SHA256SUMS` and `bash scripts/ci-qt6.sh release-assets packaging/runtime/out/release` at `03:46:03+08:00`. Both found exactly three packages and the shared manifest. Each file is below the 2 GiB GitHub release-asset limit. The assets below are in `packaging/runtime/out/release/`. [Asset receipt](assets.tsv) · [Selected results](checks.txt)

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| `VEdit-0.6.1-x86_64.AppImage` | 975,096,312 | `bb39d9dc1b75394ed70778c4a513131d7ab67a0433730b954cee01bda169d6f0` |
| `VEdit-0.6.1-x86_64.run` | 1,515,549,529 | `23423c302a39d527d797e8c4b77f1028fc929fcc230bf305623b53e94f384bff` |
| `vedit-0.6.1-linux-x86_64.tar.gz` | 1,515,548,230 | `74fd6dcc533b981b4df38942a12db0f90ac621927cb82b36399a08ed484ada8d` |
| `SHA256SUMS` | 281 | `0ea068a1dd539986f0d5b0ed801683c5923d77ce51957eef917554c86c425fa0` |

- All formats unpacked to matching AppDir contents and links, launched without FUSE and printed `vedit-app 0.6.1`. The `.run` preserved exit 2 from the deliberate invalid-fixture check and cleaned up its extraction. The AppImage `--appimage-extract-and-run` reached `launch-ready`.
- Both AppDir and extracted AppImage passed 25 F2 isolation checks covering host and user leakage and same-name shadowing, plus the runtime selfchecks. The extracted application bytes matched the rebuilt Qt executable and contained the tested Git SHA. The F2 library, probe and both translations matched the build inputs. The license gate passed all nine checks, with matching previously verified license files, pinned HDL binaries and GNU diff source RPM.
- The pinned CentOS 7.9.2009 container reported glibc 2.17 and passed the application smoke, C ABI check and startup with an empty host `PATH`. The pinned Qt image confirmed packaged startup with real host Git 2.53.0 and SVN 1.14.5. CentOS ran the pinned Slang, Slang Server, Verible, GNU diff, VHDL LS, GHDL, VSG, Scala CLI and Temurin binaries. SpinalHDL and Chisel generated RTL offline.

These results cover local no-FUSE launches, CentOS 7 userspace with the host kernel and software-rendered xcb. `/dev/fuse` was absent. Hosted PR checks, tag builds and GitHub download verification belong to the publication workflow. The tested tracked tree and index remained clean. The prior local packages remain separately preserved with their original manifest.
