# 大工程信号追踪独立验收

最终验证对应 `fa4b365c1886df84d0972034e9e03a7284f1170a`。构建前后核对了六个改动文件的 SHA-256，`crates/`、`src/` 和 `tests/` 与该提交一致。Slang 使用项目固定版本 `12.1.0+0`，SHA-256 为 `63cb60a05f6ca57f648b8e2ef6de61ee0a3132c1c9d481f831dba52388832252`。 [源码哈希](final-source.sha256) · [产物哈希](final-artifacts.sha256)

## 前后对照

真实 Qt 窗口使用 Xvfb/XCB。导入 `sources.f` 后，从 `design.sv:2:8` 按 F7 和 F9。预期驱动是 `design.sv:3:10`，负载是 `design.sv:4:14`，位置从 1 开始计数。最终回放要求日志先出现一次准确的驱动跳转，再出现一次准确的负载跳转。 [最终实窗日志](final-xcb-trace.log)

| 工程 | 原始 AST 大小 | 对照版本表现 | 最终候选 |
| --- | ---: | --- | --- |
| 204,000 条无关赋值，位于另一个顶层模块 | 600,581,206 字节 | `421dfbf` 导航返回 `signal tracing exceeded its retained AST budget`，退出码 1。基线 GUI 两次都停在 `2:8`，小对照可正常跳转。首轮修复 `07fb7cc` 通过了这个用例。 [基线](baseline-api.log) · [Slang](../baseline-slang.log) · [首轮跳转](xcb-trace.log) | F7 `3:10`，F9 `4:14` |
| 420,000 条无关赋值，在被追踪的 `top` 内 | 1,279,663,499 字节 | `07fb7cc` 双向都停在 `2:8`。修剪无关过程语法后的版本验证了双向跳转。 [Slang](same-module-ast.log) · [首轮对照](intermediate-same-module.log) · [后续跳转](followup-xcb-trace.log) | F7 `3:10`，F9 `4:14` |
| 250,000 条有效但未连接的 `wire`，同样位于 `top` | 126,284,892 字节 | 修剪无关过程语法的版本在两次动作后仍停在 `2:8`。 [Slang](same-module-wires-ast.log) · [声明用例对照](intermediate-wires.log) | F7 `3:10`，F9 `4:14` |

内存记录使用双向回放结束时的编辑器进程 `VmHWM`。这是单次样本，Slang 子进程单独测量。原始复现用例的基线 **442,756 KiB** 与首轮修复 **276,372 KiB** 可见首轮日志。声明压力从 **384,760 KiB** 降至最终候选的 **293,220 KiB**。 [首轮读数](xcb-trace.log) · [声明用例对照](intermediate-wires.log) · [最终读数](final-xcb-trace.log)

## 构建和相关回归

- 项目支持的固定镜像构建退出 0，包含 Rust 服务构建和 Qt6 编译。镜像版本为 Rust 1.99.0、Qt 6.10.2、KF6 6.24.0 和 tree-sitter 0.25.9。 [构建记录](final-qt-build.log)
- 追踪 CTest 5 项通过，用时 23.54 秒，覆盖重复实例、跨文件跳转、深层层次、长清单和缓存失效。产品 C ABI 自检 `ok=1 checks=20 failures=0`。 [Qt 测试记录](final-qt-checks.log)
- Rust release 测试 199 项通过，3 项原有 opt-in 用例为 ignored。大型过程赋值、别名端口、可选择的末尾未连接 `wire` 均通过。 [Rust 测试记录](final-rust-tests.log) · [前两轮摘要](prior-checks.log)

## 复验

以下命令从检出根目录执行。项目固定 Slang 和镜像准备见 [构建文档](../../../docs/BUILD.md)。

```bash
VEDIT_SKIP_IMAGE_BUILD=1 VEDIT_QT6_BUILD_JOBS=3 \
  VEDIT_CI_LOG_DIR=target/trace-review-build-logs/t9 \
  bash scripts/build-qt.sh --no-test

# 在固定 Qt6 镜像内从同一检出运行
ctest --test-dir target/qt6-build -V \
  -R '^vedit-signal-trace(-oversize|-deep|-many-files|-uncached)?-selftest$'
QT_QPA_PLATFORM=offscreen target/qt6-build/src/app/vedit-app \
  --state-dir /tmp/trace-ffi-state --selfcheck-ffi crates/vd-ffi/tests/fixtures/project

CARGO_HOME="$PWD/target/cargo-home" CARGO_TARGET_DIR="$PWD/target/trace-review-cargo" \
  VEDIT_SLANG="$PWD/build/slang/out/slang" \
  cargo +stable test --locked --offline --release -j 3 \
  -p vd-deeplint --lib --test hierarchy --test real_slang --test catalog
```

实窗回放用宿主 Qt 6.10.2 的发行版补丁包和 KF6 6.24.0。下方命令提供缺少的 tree-sitter 动态库，生成合成工程，再由宿主 XTest 在本地 Xvfb 投递按键。复验使用新的日志标签，所有日志和截图写入本地 `target/`。

```bash
mkdir -p target/trace-review-build-logs/pinned-runtime
docker run --rm --network none --entrypoint tar vedit-qt6-build:local \
  -cf - -C /usr/lib/x86_64-linux-gnu libtree-sitter.so.0.25 |
  tar -xf - -C target/trace-review-build-logs/pinned-runtime
bash evidence/trace-retained-budget/review/generate-fixtures.sh
TRACE_CATALOG_WAIT_SECONDS=22 TRACE_MIDDLE_WAIT_SECONDS=11 \
  TRACE_TAIL_WAIT_SECONDS=7 TRACE_EXPECT_JUMPS=1 \
  bash evidence/trace-retained-budget/review/xcb-probe.sh same-module-large replay-assignments
TRACE_CATALOG_WAIT_SECONDS=18 TRACE_MIDDLE_WAIT_SECONDS=7 \
  TRACE_TAIL_WAIT_SECONDS=5 TRACE_EXPECT_JUMPS=1 \
  bash evidence/trace-retained-budget/review/xcb-probe.sh same-module-wires replay-wires
TRACE_EXPECT_JUMPS=1 \
  bash evidence/trace-retained-budget/review/xcb-probe.sh baseline-large replay-original
```

## 验证范围

技术验收涵盖合成 SystemVerilog 工程、正式 Qt6 开发构建、相关回归和 C ABI。原始用户工程、发布包及无关功能本轮未测。

MPD 循环 `loop-20261203T011631-1d3c5b` 绑定到主工作区。切换当前目录后，探测 `ev-20261203T013900-121cc3` 仍对主工作区二进制 `629e404e…` 取哈希。最终候选二进制哈希为 `384d0c92…`，因此技术结论以候选检出内的实际构建与回放日志为准。该循环未记录正式 PASS。
