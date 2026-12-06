# VEdit

VEdit 是面向 Verilog 和 SystemVerilog 工程的 Linux 桌面编辑器。导入仿真或综合用的 `.f` 文件清单，就可以沿模块实例阅读 RTL，从信号跳到驱动端或负载端，也可以在编辑器里比较工作文件与 SVN 历史修订。

[下载 Linux x86_64 版本](https://github.com/HaroldZ32/VEdit/releases/latest) · [用户手册](docs/USER_GUIDE.md) · [报告问题](https://github.com/HaroldZ32/VEdit/issues)

![VEdit 0.6.0 简体中文工作台。中央显示 top.sv，左侧的工程面板列出已导入的 sources.f 和五个标签，右侧的模块树分别显示 u0、u1 和 io0，下面是 top 的端口和大纲](docs/images/vedit-workbench.png)

## 安装与运行

从 [VEdit 0.7.0 发布页](https://github.com/HaroldZ32/VEdit/releases/tag/v0.7.0) 下载 Linux x86_64 的 AppImage、`.tar.gz` 或 `.run` 以及同版 `SHA256SUMS`。以下以 AppImage 为例。

```sh
awk '$2 == "VEdit-0.7.0-x86_64.AppImage"' SHA256SUMS | sha256sum --check
chmod +x VEdit-0.7.0-x86_64.AppImage
./VEdit-0.7.0-x86_64.AppImage
```

没有 FUSE 时，可以给 AppImage 加上 `--appimage-extract-and-run`，也可以使用无需 FUSE 的 `.tar.gz` 和 `.run`。[三种格式的启动命令](docs/USER_GUIDE.md#附录-a-产物形态与安装)

三种格式均随附 Qt 和 HDL 分析工具，普通用户即可运行。集成终端使用宿主机的 shell，版本控制功能需要在宿主机安装 Git 或 Subversion。[0.7.0 发布说明](docs/releases/0.7.0.md)

## 打开第一个工程

1. 用 **File → Open Folder…** 在新窗口打开 RTL 工程根目录。如果只想编辑一个源文件，直接按 `Ctrl+O` 打开即可。
2. 在 **Project** 面板点击 **Import Filelist…**，选择工程的 `.f`。VEdit 会解析嵌套的 `-f`、`+incdir+`、`+define+`、`-v` 库文件与 `-y` 库目录，并在后台生成模块树。
3. 在 **Module Tree** 中双击实例跳到例化位置，右键可跳到模块定义或复制完整实例路径。**Interface** 面板显示端口方向、类型和位宽。将光标放在已保存源码的信号名上，右键选择 **Trace Driver** 或 **Trace Load** 查看直接连接。要展开跨实例的分支，选择 **Show Driver Chain** 或 **Show Load Chain**。

想试试信号追踪，可以打开仓库中的示例目录，导入 `sources.f`，再从 `top.sv` 的 `merged` 信号查看驱动链。[打开示例](tests/fixtures/signal_trace)

## 编辑、诊断与版本控制

- **代码导航与编辑**　`F12` 跳到定义，`Shift+F12` 查找引用，`Ctrl+P` 按文件名定位。右击文件标签可向四个方向分屏，共享同一编辑缓冲区。代码字体和字号可在 **Preferences → Appearance** 调整。
- **HDL 诊断**　Verilog/SystemVerilog 默认使用 slang-server 提供语义导航，也可选择 Verible。**Outline** 自动显示当前文件的诊断，包括未保存的修改。导入 filelist 后，可手动运行 **Project → Lint Project** 检查已保存的工程文件。指定顶层模块时，只检查该顶层可达的文件。
- **双栏比较**　从 **File → Compare Files…** 选择两个文件，或在文件树和文件标签的右键菜单中先选定一侧，再与另一文件比较。差异块按行对齐，中间箭头可向可写侧应用当前块，支持撤销和单侧保存。
- **Git 与 SVN**　在 **Source Control** 中查看变更、提交和历史。双击 SVN 工作树中的文件可在编辑区比较 `BASE` 与当前缓冲区。在 SVN 的文件历史或 **Project History** 中右击一条记录，可选择与 `BASE`、改动前版本或当前文件比对。 [版本控制操作](docs/USER_GUIDE.md#附录-d-版本控制面板能做什么工具链与安全边界)

## 开发插件

插件通过统一的 API 注册命令、显示面板、操作编辑缓冲区和运行工具。新项目可从发布页下载独立模板，检查、打包并安装示例插件。已有项目可下载 SDK，获取协议目录、检查工具和可复用的 Python 辅助代码。[插件开发指南](docs/PLUGIN_DEVELOPMENT.md)

## 构建与贡献

Linux 开发构建使用发行版的 Qt 6、KDE Frameworks 和 KTextEditor 开发包，以及 Rust。先安装[构建指南中的宿主依赖](docs/BUILD.md#2-在-linux-上开发-qt6-产品)，再运行：

```sh
git clone --branch dev https://github.com/HaroldZ32/VEdit.git
cd VEdit
bash scripts/build-qt.sh --host
target/qt6-host-build/src/app/vedit-app
```

此命令使用宿主的 Cargo 和 CMake，运行两项离屏冒烟测试，无需 Docker 或快照软件源。发布包使用独立的容器构建和兼容性门禁。[构建及打包指南](docs/BUILD.md)

欢迎提交 Issue 或 Pull Request。报告 HDL 分析问题时，请附上可公开的最小源码、相关 `.f` 和预期结果。代码和文档改动从 `dev` 创建分支，并向 `dev` 提交 PR。[贡献与发布流程](docs/RELEASING.md)

## 许可证

VEdit 使用 [MIT 许可证](LICENSE)。随包第三方组件的许可证和源码来源见[第三方声明](THIRD_PARTY_NOTICES.md)。
