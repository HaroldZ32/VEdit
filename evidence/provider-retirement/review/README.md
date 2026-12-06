# VEdit 0.6.3 local release review

**T5 reviewed verdict: PASS.** This review covered the integrated source, the local release payload and the shipped SDK and standalone template. GitHub Actions coverage consists of a workflow review.

## Source and packaged editor

- Reviewed integrated commit `b9a5512adee47a8312dd9e8ea6aa7ee7aece9ae7`, tree `913557e5e898e802958816a88fbdf85153f08290`. The builder compiled the product from the shared worktree before the integration commit and observed no work on a post-integration Ninja dry run of the three product binaries. The packaged executable reports `vedit-app 0.6.3`. Its SHA-256 identifies the tested binary.
- The builder's AppImage extraction contained an editor with SHA-256 `765c723bae94849d4bc2c502e30796dfa2ce91630460ece0ad57ad42ff29a2ef`, matching the build. The five owned definitions were `vedit-markdown.xml`, `vedit-systemverilog.xml`, `vedit-tcl.xml`, `vedit-verilog.xml` and `vedit-vhdl.xml`. The file inventory had zero retired-provider paths, `.jar` files or `.vepk` files. `nm --defined-only` found zero retired-provider symbols and retained `vd_job_cancel` and `vd_job_release`. `readelf -d` found no direct retired runtime dependencies in the editor, the package manager or the plugin process helper. The editor, generic plugin tools, Slang, Slang Server, Verible tools, GHDL, VHDL LS and VSG were executable.
- With an empty host `PATH`, isolated `HOME` and the offscreen Qt backend, the packaged AppRun returned the expected version, printed `--vepk --help` and produced `FFI-ABI-SELFTEST ok=1 checks=20 failures=0` from `--selfcheck-ffi crates/vd-ffi/tests/fixtures/project`. The AppRun bytes matched the current launcher. `bash src/plugins/vepk_test.sh` used a temporary wrapper around packaged `AppRun --vepk` and passed reproducibility, manifests, paths, links, resource contributions, dependency checks and install lifecycle.
- The content and filename scan covered current workflows, AppRun, runtime packaging and tests, build scripts, product sources, protocol, plugin examples and developer docs. The two docs matches are the dated PR #20 receipt in [final acceptance](../../../docs/FINAL-ACCEPTANCE-MATRIX.md#pr-20-的主机工具检查) and the pinned migration snapshot in [architecture handover](../../../docs/handover/03-architecture.md#31-主窗口怎么起按执行顺序). Other retained matches were dated evidence and unrelated scalar terms, including Unicode and LSP scalars, the SystemVerilog keyword `scalared` and the CentOS package `perl-Scalar-List-Utils`. The packaging scripts still use the [embedded KSyntaxHighlighting license scanner](../../r2-ksh-embedded/scan-embedded-defs.py).

## Release asset receipt

The reusable package workflow runs the neutral asset regression, checks the author archives against the AppImage, and uploads the five payloads and one manifest by distinct artifact IDs. The publishing job downloads those six IDs, checks the manifest digest from the package job, recomputes the exact asset metadata, and compares it with the draft release asset listing before publication.

`bash scripts/ci-qt6.sh release-assets target/core-only-final/release` exited 0 on the frozen `core-only-release` gate (`ev-20261206T080240-f49cea`). Independent `sha256sum --check --strict SHA256SUMS` returned five `OK` rows. The manifest has SHA-256 `0362740573ae71c6c33911eae4e612757da292057b90ee531b51f37c5841fddd`.

| Package | Bytes | SHA-256 |
|---|---:|---|
| `VEdit-0.6.3-x86_64.AppImage` | 220,162,552 | `29ef3c6c97bee7a1ba14e9aa081ef29d0d94fda16dd35421124ced5ae7530a9a` |
| `VEdit-0.6.3-x86_64.run` | 268,010,839 | `839af591efc64347261b0ab7d78f8e5aeb87f0f9077e037e71c41b75b61aa688` |
| `vedit-0.6.3-linux-x86_64.tar.gz` | 268,009,540 | `08c878462fee2613ccc26ed6498b3169f1f734801067afd40dd0edfe71783b4f` |
| `vedit-plugin-sdk-0.6.3-linux-x86_64.tar.gz` | 16,859 | `e3dfcd4ceebd87d696dad0f2076ea9ea6174e42a0d0c289bed066eeffba264cd` |
| `vedit-plugin-template-0.6.3-linux-x86_64.tar.gz` | 21,090 | `edeab0de9f2e2d1ed7d499206313b1fa2e20f13e1663ed9a0c1e08c4519ef75c` |

`bash scripts/ci/check-release-assets.sh` accepted the exact inventory and rejected a wrong filename, extra asset, extra manifest row and altered payload. In a separate temporary release copy using hard links for the five original payloads, `unexpected.vepk` passed strict checksum validation and the release validator rejected the added file. The original release directory was unchanged.

## Shipped SDK and template

The SDK and template archives carried identical Python protocol helpers and catalogs. The shipped SDK checker passed initialization, registration, fragmented UTF-8, coalesced events, panel updates and shutdown against the shipped template plugin.

With `template` set to the extracted template directory and `appimage` set to the final AppImage in the table, `env VEDIT_PLUGIN_DEV_IMAGE=vedit-plugin-dev:t5-cached-native bash "$template/docker-test.sh" "$appimage"` exited 0. It used the cached developer image `sha256:ac2503666e107dd58b61bca71f1eff9c3729524aff319790d388792e2ac855f7` with networking disabled and a clean home. It extracted the actual AppImage, packed and installed `hello-panel.vepk`, and drove the xcb editor under Xvfb. The run logged `PLUGIN loaded id=hello-panel kind=protocol`, showed “Panel opened” and “Hello from VEdit”, and exited successfully after Ctrl+Q. The GUI test launched the extracted AppDir through AppRun.
