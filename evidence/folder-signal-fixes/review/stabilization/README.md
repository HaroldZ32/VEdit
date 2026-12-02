# 独立复验最终 Qt6 产物

复验代码提交 `f7486fe8a0ef569ae4734ce6b1390647607cfaa0`。源码内容清单 SHA-256 为 `4a316c60039c4fa2fa1dd6858950f884fa0cab954d118309622e1f97584e1ac9`，包含所有已跟踪和新加入的交付源文件、配置及手册，排除验收产物和 MPD 记录。用于图形复验的 `vedit-app` SHA-256 为 `c85efa1f97fc6f8e790f7fe7416f7c0267a2fc3e2487e7bdde214d02acdafde1`，Rust FFI 静态库为 `e5195827208a181d72d247dd6a8f1c55934e8671cacf29793760b7674b65f9b9`。前一轮独立产物 `eae356f23b6a8020c929b9de121c146fe707badcf508b6be5b485b3a76b0d51d` 用于两个红对照。 [输入身份](source-before.log) · [产品身份](product.sha256) · [工具身份](toolchain-inputs.sha256)

## 工作树范围

从实际 Qt6 应用打开真实 SVN 1.14.5 与 Git 2.53.0 仓库的子目录。工作树先显示目录内两条变更，刷新后增至三条，切换到同名前缀的兄弟目录后仅出现 `active-old/private.sv`。行路径仍相对仓库。 [SVN](svn-product.log) · [Git](git-product.log)

## 大工程追踪

实际 Qt6 应用在 2,053 文件工程分别沿驱动和负载打开 `driver.sv:1:43`、`load.sv:1:24`。独立 4,103 文件红对照在 Slang 完成真实 AST 后暂缓其退出，把 `driver.sv` 的目标位置原子移到第 2 行。前一版仍跳到第 1 行。最终应用丢弃旧结果，留在原文件。重新发起的命令启动第二次编译并跳到 `driver.sv:2:43`。探针通过临时位置运行同一最终二进制，使产品选择受控包装器，保留真实 Slang 编译。 [驱动](driver-product.log) · [负载](load-product.log) · [过期位置红对照](cold-before.log) · [最终冷追踪](cold-after.log)

最终原生 Qt 自测在 Xvfb/xcb 下覆盖 64 层、2,104 个输入及超过 4,000 路径的冷追踪。独立使用固定 Rust 运行 14 项层级测试和一项带逗号及空格的 `TMPDIR` 重跑，验证实际超长参数列表回退。 [深层](xcb-deep.log) · [多文件](xcb-many-files.log) · [超过监视预算](xcb-uncached.log) · [Rust 参数测试](rust-argv.log)

## 追踪窗口

同一产品窗口第一次双击跳到 `top.sv` 第 7 行，追加一行注释后保存并核对文件内容。前一版在保存后关闭窗口。最终版本保留同一个窗口并允许第二次双击跳到第 8 行，显式关闭成功。原生 Qt 的窗口回归还覆盖外部修改、文件清单删除和重新导入、Slang 工具更换、另一追踪替换和跨工程失效。 [保存红对照](saved-edit-before.log) · [最终产品](saved-edit-after.log) · [保存后的界面](window-after-edit.png) · [原生 Qt 窗口](xcb-window.log)

## 构建与回归

首次官方构建的 Rust 测试链接器被 `SIGKILL`。把 Cargo 并发限制到 2、Qt 并发限制到 3 后，`bash scripts/build-qt.sh` 退出 0，Rust 服务层 284 项通过，Qt 软件渲染烟测 `M0-SMOKE ok=1`。全量 CTest 注册 107 项，100 项运行并通过，7 项因环境缺少工具跳过。显式设置 SVN 和语言服务后重跑，8 项相关 Qt 回归全部通过并覆盖两项 SVN 跳过，剩余五项也补跑通过。产品 C ABI 20 项通过。 [官方构建](build-summary.log) · [全量 CTest](ctest-full.log) · [Qt 专项、补跑与 C ABI](qt-focused.log) · [Rust 服务层](rust-build-tests.log) · [xcb 冒烟](build-xcb-smoke.log)

## 内嵌手册重建

第一次全量运行期间，仅 `docs/USER_GUIDE.md` 增加了工作树目录范围说明，其他构建输入未变。另运行 `bash scripts/build-qt.sh --no-test`，Qt 重新生成手册资源并链接产品。重建前后内容指纹一致，为 `88bb9e3a2929a45958e68c69992d2c2c8edf1343dc8658d232f4b4653edb4416`，手册 SHA-256 为 `f87c44720c96c14ad07d42e79430fd00a4031115fea721b8f20dea91639e1835`。新产品 SHA-256 为 `7da8a0c9add0ef7b0c678abd8c4f5e2ff618404a35c7e846f59f94e393d4582e`，Rust FFI 工件哈希保持一致。在实际 `Help → User Manual` 的可见内容和 Qt 内嵌资源中均读到新增说明。重链后的同工程保存、4,103 文件冷追踪和真实 SVN 产品场景再次通过。10 项受影响的 Qt 用例和 20 项产品 C ABI 检查通过。 [手册构建](manual-build.log) · [重建输入](manual-build-before.log) · [重建身份](manual-build-after.log) · [重链后 Qt 与 ABI](manual-rebuild-focused.log) · [产品手册](embedded-manual.log) · [保存复验](final-saved-edit.log) · [冷追踪复验](final-cold.log) · [SVN 复验](final-svn.log)

## 最终提交

提交 `fb42e896d16064a182cdcb3e33c1a1b913ce0d61` 与最后一次官方构建的内容指纹 `12e99d6b2cb779e509ee153415f5c618c8a0713f8192423e9ca8a3b5c2ca7b38` 一致。`bash scripts/build-qt.sh --no-test` 重建 Git 提交提示、中文翻译和受影响的 Qt 目标，退出 0。最终 `vedit-app` SHA-256 为 `fc847ac4a1355e4077e40c8b4c956a9a5a2f19077132c37ad4f6aa7f243ba1ad`。107 项全量覆盖来自上面的代码检查。最后这次重链补跑的 11 项 Qt 回归与 20 项产品 C ABI 检查全部通过。 [最终构建](git-build.log) · [最终提交与产物身份](final-commit-identity.log) · [最终 Qt 专项](git-rebuild-focused.log) · [最终文档检查](final-docs.log)

用实际产品打开 Git 子目录，仓库在目录内和同级目录各暂存一项。列表仅包含打开目录内的改动，提交对话框明确提示会包含仓库内所有已暂存文件。取消后索引与 HEAD 均保持原样。确认后新提交恰好包含两条暂存路径，索引清空。专项检查也覆盖目录外未解决冲突时拒绝继续。 [提示红对照](git-mixed-before.log) · [取消](git-mixed-cancel.log) · [确认](git-mixed-commit.log)

同一二进制再次验证 SVN 目录范围及刷新、手册内嵌内容、保存后保留结果窗口、4,103 文件冷追踪拒绝过期结果并重新导航。 [SVN](final-svn-scope.log) · [手册](final-help.log) · [窗口](final-window.log) · [冷追踪](final-large-cold.log)

## 验收范围

使用固定 Qt6 与 Rust 镜像、真实 Slang、真实版本控制客户端、本地 `file://` 仓库和合成 HDL。产品图形运行使用 Xvfb/xcb，鼠标输入由 Qt Test 合成。覆盖范围为裸 Qt6 构建产物，实际客户工程、远端仓库和发布包在本轮的观测范围之外。 [上一轮环境与基线](../README.md)
