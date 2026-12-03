# 大工程信号追踪复现

基线 `421dfbf8aa3e7f141b14aced11bfdf3cf14d8438`，slang `12.1.0+0`，二进制 SHA-256 `63cb60a05f6ca57f648b8e2ef6de61ee0a3132c1c9d481f831dba52388832252`。原工程未提供，以下为合成 SystemVerilog 工程。本页所链接的 Rust 和 slang 日志将本机路径写成相对路径，保留文件名、输出和测量值。

## 修复前

`design.sv` 只有一个目标信号。

```systemverilog
module top(input logic d, output logic q);
  wire signal;
  assign signal = d;
  assign q = signal;
endmodule
```

`noise.sv` 是另一个顶层 `module unrelated; ... endmodule`，与 `top` 无连接。生成 34 个命名过程块 `initial begin : noise_N`，每块声明 `integer local_value;`，然后写 6,000 行 `local_value = 1;`。两份文件一起交给 `vd_deeplint::elaborate_navigation`，使用 `HierarchyOptions::default()` 加固定的 slang 路径。`TraceIndex::query` 在 `design.sv` 第 1 行第 7 列（从 0 开始）分别查询两个方向。小对照仅含 1 个块和 1 行赋值。

- 小对照有 2 个实例、3 个信号。驱动 `top.d → top.signal` 位于 `(2, 9)`，负载 `top.signal → top.q` 位于 `(3, 13)`。两个查询各匹配一次。[导航日志](baseline.log)
- 大输入共 204,000 条局部赋值，`noise.sv` 为 4,285,990 字节。真实 slang 单独成功 elaboration，0 errors、0 warnings，生成 600,581,206 字节 AST。导航失败，返回 0 个实例和信号。面向用户的错误原文为 `the elaborated AST JSON could not be read: signal tracing exceeded its retained AST budget`。[slang 日志](baseline-slang.log) · [导航日志](baseline.log)

## 修复前的预算语义

基线 `421dfbf` 在 `crates/vd-deeplint/src/hierarchy/navigation/ast.rs` 中通过一次流式读取建立完整投影。基线的内部计量配额为 256 MiB，每个保留的 map 计 256，每个字段计 128 加键及字符串值的字节数，每个数组项计 64，另计实例体引用字符串的长度。配额与源 AST 的文件大小、进程 RSS 是三个不同的量。过程赋值的 `Assignment`、`NamedValue` 及其包装对象都进入旧投影，连仅引用块局部符号的赋值也要扣配额。`navigation.rs` 建图时只解析当前作用域的可追踪 `Net`、`Variable` 和 `Port` 地址，块局部符号不会产生边。投影失败发生在 `navigation::read_design` 调用 `build_design` 之前，建图有自己的 256 MiB 配额与独立错误信息。

生产调用来自 `crates/vd-ffi/src/deeplint/trace_jobs.rs`，出错时 C ABI 通过 `crates/vd-ffi/src/deeplint.rs` 转发 `LintFailure::user_message()`。Qt 状态消息由 `src/workspace/signal_trace/signal_trace_integration.cpp` 加上信号追踪失败前缀。

此前批次的同类大工程测试只锁定原始 JSON 的 100,663,296 字节门槛。本次衡量的是后续引入的投影配额。[此前证据](../trace-lint-svn/trace/README.md)

## 第一阶段的紧凑投影

追踪投影把每次有效的名称引用表示为独立的表索引。表只保存符号地址、共享源文件路径索引和坐标。只用于遍历的表达式包装以有序子节点序列表示。赋值、选择、拼接和端口连接保留建图所需结构。投影和展开建图各自仍有 256 MiB 配额，达到配额时沿用结构化失败。slang 仍生成完整的临时 AST，编译器内存和临时文件空间是独立成本。

- 两个真实 slang 回归在基线上都命中同一个投影错误。修复后，600,581,206 字节样例返回 2 个实例和 3 个信号，双向端点与小对照一致。[大工程回归失败日志](regression-red.log) · [有效赋值回归失败日志](regression-aliased-red.log) · [修复后测试日志](rust-tests.log)
- 第二个样例在 `leaf` 中有 80,000 条真实 `signal = d` 过程赋值。两层实例中的两份 `leaf` 通过别名复用实例体。两个实例各保留全部 80,000 个过程驱动，包括首尾位置。回归还验证两层输出端口和两个负载的实例路径。[修复后测试日志](rust-tests.log)
- 同一大工程以相同流程分别调用旧版及修复版 `elaborate_navigation`。Rust 进程的 `/proc/self/status` `VmHWM` 从 260,664 KiB 降至 171,744 KiB，slang 子进程峰值分别是 1,542,984 KiB 和 1,547,900 KiB。旧版在 3.845 s 以预算错误退出，修复版在 4.977 s 完成读取与建图。以上为单次对照，没有推断常态耗时。[前后对照日志](baseline-fixed-probe.log)

从工作树根目录运行，`VEDIT_SLANG` 指向固定版本的 slang：

```sh
cargo +stable test --locked --offline --release -p vd-deeplint --lib --test hierarchy --test real_slang --test catalog
cargo +stable fmt --all -- --check
cargo +stable clippy --locked --offline -p vd-deeplint --all-targets -- -D warnings
```

Rust 测试 197 项通过，3 项原有测试按配置忽略。最终源码的 Qt6 构建和编辑器动作见[独立验收](review/README.md)。

## 两遍解析的扩大验证

`07fb7cc92d292d151bef5b8eba09f90309bbc46a` 的紧凑投影在 408,000 条无关局部赋值时仍会触发原投影预算。补充修复先流式扫描实例体的直接可追踪声明，只记录 `Net`、`Variable` 和 `Port` 的数值地址。第二遍重读同一个临时 AST，在建立引用表之前过滤只涉及过程局部变量的引用。两遍共享保留预算。抛弃无可追踪引用的赋值与过程后，即使把大量局部赋值放在目标信号的同一模块，保留量也不随局部语句数量增长。之前的 80,000 条有效赋值与多实例回归仍通过。

- 生产入口在同模块 408,000 条局部赋值的旧版返回预算错误，Rust `VmHWM` 为 286,264 KiB。新版在同模块 408,000 条和 816,000 条时均返回 `design.sv` 的 `(2,9)` 驱动及 `(3,13)` 负载。对应 Rust `VmHWM` 是 3,268 和 3,244 KiB，slang 子进程峰值为 2,243,200 和 3,790,460 KiB。独立模块内 408,000 条的新版也返回这两个端点。探针的 `same-module` 参数将噪声写入 `noise.svh`，由目标模块在两条连续赋值之后 include。[旧版翻倍失败](doubled-red.log) · [同模块前后与四倍对照](doubled-and-quadrupled.log)
- 解析器回归在同一个作用域内插入 1、10,000、20,000 和 40,000 条无关局部赋值，每次投影计费都是 5,266 字节，投影结构与建图结果完全相同。该回归还验证先引用后声明的信号、`全局信号 = 局部变量` 的单侧驱动、`局部变量 = 全局信号` 的单侧负载及源坐标。最终 Rust 聚焦测试 198 项通过，3 项原有测试忽略，格式检查和严格 Clippy 通过。[流式修复测试日志](streaming-rust-tests.log)
- 用户可直接选择的 `wire` 声明仍进入索引。两遍解析版本在同模块有 100,000 条独立声明时返回 100,003 个信号，250,000 条时仍命中投影预算。下面记录了进一步压缩可选声明的结果。[声明边界日志](wire-boundary.log)

## 紧凑声明记录

投影将 `Net`、`Variable`、`Port` 的类型、名称、数值地址和源坐标保存在紧凑记录中。源路径与表达式引用共用同一个表。归属、重复名称、端口信息和图配额沿用原规则。

- 用真实 slang 对目标模块 include 一个 `noise.svh`，其中包含 `wire unused_0;` 到 `wire unused_249999;`。声明压缩前，生产入口复现了投影预算错误。修复后有 250,003 个可查询信号，最后一条 `top.unused_249999` 在 `noise.svh` 的 `(249999, 7)` 唯一匹配且无驱动。`top.signal` 的驱动和负载仍分别位于 `design.sv` 的 `(2, 9)` 和 `(3, 13)`。坐标从零开始。[真实回归失败](wire-red.log) · [前后对照](wire-compact-probe.log)
- 250,000 条样例的新版 Rust `VmHWM` 为 189,844 KiB，包含游标索引构建。前一版本在投影失败时为 219,700 KiB。新版使用 400,000 条相同结构的声明、相同源路径量级时，触发独立的 `the design exceeds the signal trace graph budget`。图计费还受路径及名称长度影响，这里记录的是样例的实测边界。[探针日志](wire-compact-probe.log)
- 最终 Rust 聚焦测试 199 项通过，3 项原有测试忽略。此前 80,000 条真实过程赋值、别名实例、层级端口及局部噪声回归都通过。局部语句从 1 条增加到 40,000 条的投影计费始终为 4,798 字节。最终源码重新跑同模块的 408,000 条和 816,000 条真实局部赋值，两个样例均返回相同双向端点，Rust `VmHWM` 分别为 3,264 和 3,100 KiB。格式检查、严格 Clippy 和 `git diff --check` 均通过。[最终测试日志](compact-declaration-tests.log) · [真实局部噪声复测](final-noise-probe.log)
