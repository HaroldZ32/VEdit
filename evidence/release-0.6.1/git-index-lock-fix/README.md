# VEdit 0.6.1 Git index contention repair

Base candidate `5a4430cd6c2558cf46580763e81cef025861983e`. The earlier native Qt replay traced `git status --porcelain --branch` taking an exclusive `index.lock` while the user confirmed a commit. The commit encountered the existing lock before the status child renamed it into the index. [Prior syscall evidence](../independent-qa/git-index-lock.log)

The Git read runner now sets `GIT_OPTIONAL_LOCKS=0` per child process after merging the host and imported environments. Git status, branch and revision lookups, and the other allowed reads share this runner. The separate write runner keeps the caller's existing environment and Git's usual locking. This patch changes `crates/vd-vcs/src/runner.rs` and `crates/vd-vcs/tests/host_execution.rs`.

## Deterministic regression

The host-shell integration test supplies `GIT_OPTIONAL_LOCKS=1` in the fixture's imported environment and asserts the value in a wrapper that then executes real Git. With the outer environment variable unset, Git's stage operation (`add`) receives `1`. The status, branch and revision (`rev-parse`), and tracked-file (`ls-files`) reads must receive `0`. The test checks the staged file and the read results as well. Before the runner change it failed at status with `git status expected GIT_OPTIONAL_LOCKS=0`. After the change the same test passed on bash, csh, tcsh, fish and dash with Git 2.53.0. The host test skipped its optional SVN part because the host clients were unavailable. [Before](rust-red.log) · [After](rust-green.log)

The full `vd-vcs` suite reported 88 passed, zero failed, and Clippy with `-D warnings` passed. Workspace formatting and `git diff --check` passed. [Rust suite and lint](rust-suite.log) · [Formatting](format.log)

## Native Qt replay

The pinned Rust build refreshed `libvd_ffi.a` and the pinned Qt6 image relinked `vedit-workspace-vcs-selftest` against it. The initial `xvfb-run` launcher blocked before starting the application. A private Xvfb server using `-displayfd` reported readiness and the same binary ran to completion with Git 2.53.0, SVN 1.14.5 and `GIT_OPTIONAL_LOCKS` unset in the test process. All 722 checks passed. The mixed-index scenario confirmed the folder-scoped rows, cancel preserving the index, and commit including both staged paths. The scoped conflict checks passed too. [FFI build](rust-ffi-build.log) · [Native replay](qt-scoped-git.log) · [Source hashes](source.sha256)
