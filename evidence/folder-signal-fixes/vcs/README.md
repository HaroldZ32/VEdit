# 工作树目录范围回归

基线为 `ed048edb13a53cae37a9a5a2f54287bffb5ab824`。在 `fix/folder-signal-tracing` 工作树应用补丁后重建。Qt 使用 `vedit-qt6-build:local`（镜像 `sha256:675ee2a62f2518aae8a61905e4c28c40dc1f780e75afb007082dca4bc6f9daf5`），Rust 使用 1.99.0，客户端使用 SVN 和 svnadmin 1.14.5、Git 2.53.0。仓库均为测试生成的本地仓库。

| 场景 | 实测结果 | 证据 |
| --- | --- | --- |
| 修复前复现 | 产品 SVN 面板的打开目录、刷新、同一工作副本内切换和切回共 4 项失败。Git 子目录列表出现 4 行，预期 2 行，切换到兄弟目录也失败。 | [baseline.log](baseline.log) |
| SVN 产品入口 | `ApplicationShell::setProjectRoot` 打开工作副本子目录。面板显示目录内的文件和递归子目录变更，排除父目录文件及同名前缀的兄弟目录。手动刷新显示新文件，切到兄弟目录只显示其变更，切回恢复原列表。 | [qt-tests.log](qt-tests.log) |
| SVN 行操作 | 工作副本相对路径用于真实双击对比，覆盖修改、增加、删除及未跟踪文件。原有 SVN 工作副本选择、监测和写入回归通过。 | [qt-tests.log](qt-tests.log) |
| Git | 打开 `rtl` 只显示 `rtl/a.sv` 和 `rtl/b.sv`，`rtl/a.sv` 可显示真实差异，切换至 `rtl-other` 显示其变更。Rust 解析测试检查空格、中文路径和 rename 的目标路径。 | [qt-tests.log](qt-tests.log) · [rust-tests.log](rust-tests.log) |
| 可见 Qt 面板 | xcb 与 Xvfb 下运行相同产品测试，全套 `SVN-WORKBENCH failures=0`。截图显示工作树的 6 行，该镜像的默认字体将中文文件名显示为方框，路径本身由 UI 测试断言。 | [xcb-tests.log](xcb-tests.log) · [working-open-folder.png](working-open-folder.png) |

[cli-scope.log](cli-scope.log) 比较整个仓库和限定范围的实际客户端输出。SVN 用工作副本为工作目录，传入相对目标（含空格和 `@`），XML 保留工作副本相对路径。Git 从打开的目录运行 `git status --porcelain --branch -z -- .`，保留仓库相对路径并以 NUL 分隔。

## 复验命令

在工作树根目录构建 Rust 静态库并跑 VCS 测试。`VEDIT_SVN` 用于产品的客户端解析，另外两个变量用于测试仓库准备。`CARGO_HOME` 可指向已缓存本项目依赖的 Cargo 目录。

```sh
export VEDIT_SVN_BIN=/absolute/path/to/svn
export VEDIT_SVN="$VEDIT_SVN_BIN"
export VEDIT_SVNADMIN=/absolute/path/to/svnadmin
cargo build --locked --offline --release -p vd-ffi
cargo test --locked --offline -p vd-vcs
cargo clippy --locked --offline -p vd-vcs --all-targets -- -D warnings
cargo fmt -p vd-vcs -- --check
git diff --check
```

在 Qt 构建镜像内挂载工作树及测试所用客户端，保留上述三个客户端变量。CMake 使用 `target/release/libvd_ffi.a` 和 `crates/vd-ffi/include`。

```sh
cmake -S . -B target/vcs-folder-product -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DVEDIT_RUST_FFI_LIB="$PWD/target/release/libvd_ffi.a" \
  -DVEDIT_RUST_FFI_INCLUDE="$PWD/crates/vd-ffi/include"
cmake --build target/vcs-folder-product --parallel 5 \
  --target vedit-svn-workbench-selftest vedit-workspace-vcs-selftest vedit-svn-workspaces-selftest
VEDIT_NO_ENV_AUTOCAPTURE=1 ctest --test-dir target/vcs-folder-product -j 2 -V \
  -R '^vedit-(svn-workbench|workspace-vcs|svn-workspaces)-selftest$'
```

CTest 返回 0，3 项通过。Rust 测试报告 88 项通过，Clippy、格式和 `git diff --check` 均返回 0。截图 SHA-256 为 `94aa8d51771520d878b00d468c8705bc4b5e0c6eb54a3c71dd458ef1b88f93ec`。
