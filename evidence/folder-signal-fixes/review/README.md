# 三项修复的独立 Qt6 验收

验收按项目根目录的 `.mpd/plans/current-folder-and-signal-tracing.md` 执行。以 `origin/dev` 的 `ed048edb13a53cae37a9a5a2f54287bffb5ab824` 为基座，在三项修复交付后构建合并的工作树。编译前后，排除文档和验收证据的 diff SHA-256 均为 `d4b035ae4965af771e0165bd60029e508485a4f6cc5513946d52812add9df628`。Qt6 产品 SHA-256 为 `eae356f23b6a8020c929b9de121c146fe707badcf508b6be5b485b3a76b0d51d`，Rust FFI 静态库为 `f22f8cf62c6a68d8b731b6b452d9224a3be9d670c74f29fd017216fbcbbc598d`。文档门禁记录 `ev-20261202T170247-569d5d` 关联工作区的 T5 验证环，交付分支的文档检查另有日志。[构建前身份](source-before.log) · [构建后身份](source-after.log) · [交付分支文档](docs-product.log)

## 1. 工作树按打开文件夹展示

在真实 SVN 1.14.5 `file://` 工作副本及 Git 2.53.0 本地仓库中，修改 `active/direct.sv`、`active/sub/deep.sv`、`active-old/private.sv` 和 `parent.sv`。用产品的命令打开 `active`，两个后端均只显示前两条，保留仓库相对路径。新增 `active/sub/after-refresh.sv` 后点击 `Refresh`，两个后端均更新到三条。从 `File → Open Folder…` 切到 `active-old` 后，列表均只显示 `active-old/private.sv`。面板专项测试也用真实客户端检查了 SVN 比对入口和 Git diff。预热版本的 SVN 正常显示四条全仓行的对照日志附后。 [SVN 产品日志](svn-product.log) · [Git 产品日志](git-product.log) · [SVN 界面](working-tree-svn.png) · [预热对照](svn-scope-preheat.log) · [Qt 专项](qt-focused.log)

## 2. 大型 HDL 工程的驱动和负载追踪

在 Qt6 产品中经导入确认框加载独立生成的 2,053 文件 SystemVerilog 清单，HDL 共 149,935 字节。光标位于 `top.sv:2:9` 的 `net`，触发 `Project` 菜单同一 QAction 的 `Trace Driver` 和 `Trace Load`，两次均启用。驱动打开 `driver.sv:1:43` 的端口定义，负载打开 `load.sv:1:24` 的端口定义。预热版本展开了同一清单，两个命令均禁用。在 Xvfb/xcb 下另跑两个大型夹具。64 层实例的 AST 为 138,498,951 字节，2,104 文件夹具的 AST 为 138,402,483 字节。两组均通过 Qt 命令打开 `leaf.sv:1:57` 和 `top.sv:6:19` 的断言。Rust 专项覆盖额外的深层解析与导航边界。 [驱动产品日志](driver-product.log) · [负载产品日志](load-product.log) · [预热对照](trace-wide-preheat.log) · [深层 XCB](xcb-deep.log) · [多文件 XCB](xcb-many-files.log) · [Rust 专项](rust-focused.log)

## 3. 双击结果后保持窗口

在实际 Qt6 产品的 `Trace Load` 窗口里，第一次双击跳到 `top.sv` 第 7 行，原窗口仍可见，第二次双击继续跳到第 8 行；显式关闭生效。预热版本第一次跳转后原窗口隐藏。专项 Qt 测试还通过了同工程编辑文件、切换焦点、同根模型刷新、开始下一次追踪、切换工程和切换后拒绝旧异步回调的断言。 [产品日志](window-product.log) · [第一次跳转后的窗口](window-after-jump.png) · [预热对照](trace-window-preflight.log) · [Qt 专项](qt-focused.log)

## 构建与回归

`VEDIT_SKIP_IMAGE_BUILD=1 VEDIT_CI_LOG_DIR=target/reviewer-final VEDIT_QT6_BUILD_JOBS=4 bash scripts/build-qt.sh` 退出 0。Rust 服务层 284 通过，Qt 注册 106 项，99 项运行并通过，7 项环境跳过，xcb 软件渲染冒烟 `M0-SMOKE ok=1`。显式配置现代 SVN 与语言工具后，七项相关 Qt CTest 和二十项产品 C ABI 检查通过，覆盖默认构建中跳过的两个 SVN 用例。其余五个跳过的 Qt 用例用实际语言服务重跑也均通过，合计 106 个注册用例实际通过。补跑的 Rust 专项共 193 通过，3 个现有可选目录用例忽略。 [官方构建](build-summary.log) · [完整 CTest](ctest-full.log) · [Qt 专项与 ABI](qt-focused.log) · [语言工具补跑](skipped-toolchain-rerun.log) · [Rust 构建测试](rust-build-tests.log) · [Rust 专项](rust-focused.log)

## 环境与边界

用已缓存的项目固定 Rust 1.99.0 和 Qt 6.10.2 / KF6 6.24.0 镜像，Slang CLI 工件哈希匹配 `scripts/versions.env`。产品 UI 用 Xvfb/xcb 软件渲染，独立探针驱动产品 QAction、Qt 选择框和 Qt 合成鼠标事件，从实际 Qt 小工具及 KTextEditor 光标读取结果。旧客户端测试用真正的 SVN 1.7.14 通过 Qt 原生工作台和 Rust `svn_compare_e2e`，其中 Qt 断言覆盖打开目录、刷新、切换和切回。产品外部探针在 Qt 容器内直接使用另一种旧客户端加载器配置时，预热和修复后的版本都无法识别客户端版本，该配置的工作树观测以运行明确的原生专项为准。验证范围是生成的 HDL、Linux 构建产物和本地仓库，实际用户工程、远端 SVN 及发布包在本次观测范围之外。预热产物是在并行开发阶段构建的，旧行为仅作对照。写入方在纯基座上的复现保存在相邻目录。 [镜像与工具](toolchain.log) · [旧客户端 Qt 专项](qt-svn17.log) · [旧客户端探针](svn17-product.log) · [预热产物身份](preheat-binary.sha256)
