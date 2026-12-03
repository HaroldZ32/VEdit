# VEdit 0.6.1 independent final candidate review

**GO for the local release candidate.** Tested `release/0.6.1` at `02953759600b9538fd8f5286e7becbbb22b67744`, tree `3866579a28a1b37a19a7f5b5403e23611a8aa28b`, on 2026-12-03 (Asia/Shanghai). The tracked source and index matched the tested commit. The workspace version command reported `0.6.1`. The exact source hashes recorded for the runner and regression test passed `sha256sum --check --strict`.

## Git index contention

- **T4 failure.** On `5a4430cd6c2558cf46580763e81cef025861983e`, two default-lock native Qt runs failed at `vcs.git.folder.commit-keeps-index-scope` with an existing `.git/index.lock`. The syscall trace showed a background `git status --porcelain --branch` taking the exclusive lock before the confirmed commit attempted to acquire it. Two other default-lock runs and the `GIT_OPTIONAL_LOCKS=0` gate control passed. [Sanitized T4 trace](../independent-qa/git-index-lock.log)
- **T5 regression.** The recorded host-shell test injects `GIT_OPTIONAL_LOCKS=1` into the test profile. Before the fix it failed because `status` received the wrong value. After the fix, `status`, `rev-parse` and `ls-files` received `0`, and `add` received `1`. The green run passed with Bash, csh, tcsh, fish and dash. The test record and fix describe the exact inputs and outcomes. [T5 repair evidence](../git-index-lock-fix/README.md)
- **T7 native replay.** Ran `env -u GIT_OPTIONAL_LOCKS xvfb-run -a vedit-workspace-vcs-selftest --selfcheck` twice under xcb in pinned Qt image `sha256:21b17947963ee00e16e71fcdd20b4bbb051ab9ad28b988035b12262d8263790b` with Git 2.53.0 and SVN 1.14.5. Each run exited 0 and reported `WORKSPACE-VCS-SELFTEST ok=1 checks=722 failures=0`. Folder rows, mixed staging, commit wording, cancellation and the confirmed commit passed on both runs. Selftest binary SHA-256 `29342c28304319362fca3621dcce59a513ef32dae10d1cb218f3df24a3a193d9`.
- **T7 packaged GUI.** Ran the final extracted AppImage `AppRun --no-session-restore --state-dir <profile> <fixture>/visible` under Xvfb/xcb with host Git 2.53.0, an isolated profile and `GIT_OPTIONAL_LOCKS` unset. Opened Source Control with `Ctrl+Alt+C`. The dialog stated that the commit includes all staged changes in the repository, including files outside the open folder. Cancel preserved HEAD, the index SHA-256 and porcelain status. After Refresh, the confirmed commit included exactly the two staged file versions, one inside and one outside the open folder. The further edit to the staged inner file and the separate unstaged file both remained in the working tree. The index had no staged paths left, and the fixture had no leftover `index.lock`. The application exited 0 after Ctrl+Q. [Fixture and syscall observations](mixed-git.log)

## Final packages

`packaging/runtime/out/release/` contained exactly these four regular files. `sha256sum --check --strict SHA256SUMS` exited 0 with exactly one entry per package. Independent `stat` and `sha256sum` matched the package lane's asset receipt. All four files were below 2 GiB.

| File | Bytes | SHA-256 |
|---|---:|---|
| `VEdit-0.6.1-x86_64.AppImage` | 975096312 | `bb39d9dc1b75394ed70778c4a513131d7ab67a0433730b954cee01bda169d6f0` |
| `VEdit-0.6.1-x86_64.run` | 1515549529 | `23423c302a39d527d797e8c4b77f1028fc929fcc230bf305623b53e94f384bff` |
| `vedit-0.6.1-linux-x86_64.tar.gz` | 1515548230 | `74fd6dcc533b981b4df38942a12db0f90ac621927cb82b36399a08ed484ada8d` |
| `SHA256SUMS` | 281 | `0ea068a1dd539986f0d5b0ed801683c5923d77ce51957eef917554c86c425fa0` |

AppImage `--appimage-extract`, `tar -xzf` and `.run --extract` each exited 0. `diff -qr --no-dereference` matched all three extracted payloads to the build AppDir. The inventories agreed on 13,665 regular files, 2,380 directories, 207 symlink targets and all non-directory modes. The AppImage runtime's extraction command created directories with mode `0700`. `unsquashfs -lln` at the AppImage's reported offset verified all 2,380 archived directories were `0755`, matching the tar and run extractions. Required executable tools were present, including Slang and Slang Server, Verible, VHDL LS, GHDL, VSG, Java, Scala CLI, sbt and Metals. The packages resolve Git and SVN from the host.

All three `bin/vd-app` files matched the 179,907,536-byte `target/qt6-build/src/app/vedit-app` byte for byte. Its SHA-256 was `4eb410975d4773c619087878ad1f34a1f7f898217f4236fe57e92903200b67c3`. The binary embedded the full tested commit in UTF-16LE. Each `AppRun --version` returned `vedit-app 0.6.1` and each `--selfcheck-ffi crates/vd-ffi/tests/fixtures/project` returned `ok=1 checks=20 failures=0`. The direct `.run --version` and AppImage `--appimage-extract-and-run --version` also succeeded. Help → About VEdit in the extracted AppImage displayed `Version 0.6.1`.

## Limits

The GUI replay used software-rendered xcb and a synthetic local repository. Host `strace -ff -ttt -e trace=execve,openat,rename,unlink` captured six Git status children with zero exclusive index-lock opens and one exclusive open by the confirmed commit. This is finite replay coverage alongside the deterministic T5 regression. The extra traced native-selftest invocation exited 127 because the pinned Qt image lacked `strace`. The syscall check was performed on the packaged GUI with the host's tracer.

`/dev/fuse` was absent, so the AppImage launches exercised extraction. The package lane records the full Rust and Qt gates, private-runtime isolation and CentOS 7.9/glibc 2.17, separately from the checks above. The GO applies to the local assets listed here. Hosted release PR checks, the tag build and public download verification remain publication stages. [Package lane evidence](../candidate/README.md) · [Release checklist](../../../docs/RELEASING.md)
