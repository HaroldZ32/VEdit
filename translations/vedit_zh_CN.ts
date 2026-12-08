<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_CN" sourcelanguage="en">
<context>
    <name>SlangBuildInspection</name>
    <message><source>Realtime Slang Filelist</source><translation>实时 Slang 文件清单</translation></message>
    <message><source>Open a source file to inspect its realtime inputs.</source><translation>请打开一个源文件以查看其实时输入。</translation></message>
    <message><source>Realtime analysis is unavailable for the active document.</source><translation>当前文档无法进行实时分析。</translation></message>
    <message><source>The active realtime backend is not Slang.</source><translation>当前实时诊断后端未使用 Slang。</translation></message>
    <message><source>Waiting for Slang to acknowledge the active document's build file.</source><translation>正在等待 Slang 确认当前文档的编译清单。</translation></message>
    <message><source>The current Slang session failed. No build file can be confirmed.</source><translation>当前 Slang 会话失败，无法确认编译清单。</translation></message>
    <message><source>Snapshot of the build file acknowledged by Slang. Refresh to inspect the current session.</source><translation>下方为 Slang 已确认接收的编译清单。点击刷新可查看当前会话。</translation></message>
    <message><source>No acknowledged project build file is available.</source><translation>暂无 Slang 已确认的工程编译清单。</translation></message>
    <message><source>No generated build file is available for these standalone inputs.</source><translation>当前为独立文件分析，未生成编译清单。</translation></message>
    <message><source>Generated input</source><translation>生成的编译输入</translation></message>
    <message><source>Absolute path</source><translation>绝对路径</translation></message>
    <message><source>Input contents</source><translation>输入内容</translation></message>
    <message><source>Find in input</source><translation>在输入中查找</translation></message>
    <message><source>Find Next</source><translation>查找下一个</translation></message>
    <message><source>Copy Contents</source><translation>复制内容</translation></message>
    <message><source>Refresh</source><translation>刷新</translation></message>
    <message><source>This generated unit is unavailable or exceeds 4 MiB.</source><translation>此生成的编译单元不可读取，或超过 4 MiB。</translation></message>
    <message><source>No private symlink aliases are available.</source><translation>未发现私有符号链接别名。</translation></message>
    <message><source>Active document: %1</source><translation>当前文档：%1</translation></message>
    <message><source>Project scope: %1</source><translation>工程范围：%1</translation></message>
    <message><source>Standalone file scope</source><translation>独立文件范围</translation></message>
    <message><source>VEdit added a private -y directory for library aliases.</source><translation>VEdit 为库别名自动添加了私有 -y 目录。</translation></message>
    <message><source>No project -y options were forwarded.</source><translation>未向 Slang 传递工程配置中的 -y 选项。</translation></message>
    <message><source>Project -y options forwarded: %1</source><translation>已传递的工程 -y 选项：%1 项</translation></message>
    <message><source>Acknowledged build file</source><translation>已确认的编译清单</translation></message>
    <message><source>Compilation unit for %1</source><translation>%1 的 -C 编译单元</translation></message>
    <message><source>Private library aliases</source><translation>VEdit 私有库别名</translation></message>
</context>
<context>
    <name>QObject</name>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="268"/>
        <source>empty: use the resolved toolchain</source>
        <translation>空：使用已解析的工具链</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="271"/>
        <source>Choose %1</source>
        <translation>选择 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="275"/>
        <source>Select %1</source>
        <translation>选择 %1</translation>
    </message>
</context>
<context>
    <name>VEdit</name>
    <message>
        <source>Copy Relative Path</source>
        <translation>复制相对路径</translation>
    </message>
    <message>
        <source>Select for Compare</source>
        <translation>选择以进行比较</translation>
    </message>
    <message>
        <source>Compare with Selected</source>
        <translation>与所选文件比较</translation>
    </message>
    <message>
        <source>Copy</source>
        <translation>复制</translation>
    </message>
    <message>
        <source>Paste</source>
        <translation>粘贴</translation>
    </message>
    <message>
        <source>The copied file is no longer available.</source>
        <translation>复制的文件已不可用。</translation>
    </message>
    <message>
        <source>Choose a folder to paste the file into.</source>
        <translation>请选择要粘贴到的文件夹。</translation>
    </message>
    <message>
        <source>Could not copy file %1</source>
        <translation>无法复制文件 %1</translation>
    </message>
    <message>
        <source>Copied &apos;%1&apos;</source>
        <translation>已复制「%1」</translation>
    </message>
    <message>
        <source>Selected for comparison: %1</source>
        <translation>已选为比较对象：%1</translation>
    </message>
    <message>
        <source>Filelists</source>
        <translation>文件列表</translation>
    </message>
    <message>
        <source>Libraries</source>
        <translation>库</translation>
    </message>
    <message>
        <source>Options</source>
        <translation>选项</translation>
    </message>
    <message>
        <source>Recent Searches</source>
        <translation>最近搜索</translation>
    </message>
    <message>
        <source>No Recent Searches</source>
        <translation>暂无最近搜索</translation>
    </message>
    <message>
        <source>Instance</source>
        <translation>例化名</translation>
    </message>
    <message>
        <source>Module Name</source>
        <translation>模块名</translation>
    </message>
    <message>
        <source>Top-level definition</source>
        <translation>顶层定义</translation>
    </message>
    <message>
        <source>Double-click to go to the instantiation</source>
        <translation>双击转到例化位置</translation>
    </message>
    <message>
        <source>Double-click to go to the top-level definition</source>
        <translation>双击转到顶层定义</translation>
    </message>
    <message>
        <source>Exact instance data is unavailable. Showing the module definition hierarchy.</source>
        <translation>无法获取精确的例化数据，当前显示模块定义层级。</translation>
    </message>
    <message>
        <source>No elaborated top belongs to the module catalog.</source>
        <translation>模块索引中没有展开后的顶层模块。</translation>
    </message>
    <message>
        <source>Module tree ready — double-click to open an instantiation or a top-level definition.</source>
        <translation>模块树已就绪。双击打开例化位置或顶层定义。</translation>
    </message>
    <message>
        <source>%1 has no instantiation position in the module catalog</source>
        <translation>模块索引中没有 %1 的例化位置</translation>
    </message>
    <message>
        <source>%1 instantiation</source>
        <translation>%1 的例化位置</translation>
    </message>
    <message>
        <source>Checking SVN status…</source>
        <translation>正在检查 SVN 状态…</translation>
    </message>
    <message>
        <source>Ignore File…</source>
        <translation>忽略文件…</translation>
    </message>
    <message>
        <source>Ignore Pattern…</source>
        <translation>忽略匹配模式…</translation>
    </message>
    <message>
        <source>Rename With SVN…</source>
        <translation>通过 SVN 重命名…</translation>
    </message>
    <message>
        <source>Revert SVN Changes…</source>
        <translation>还原 SVN 更改…</translation>
    </message>
    <message>
        <source>File History</source>
        <translation>文件历史</translation>
    </message>
    <message>
        <source>Compare With BASE</source>
        <translation>与基准版本 (BASE) 比较</translation>
    </message>
    <message>
        <source>Compare With HEAD</source>
        <translation>与最新版本 (HEAD) 比较</translation>
    </message>
    <message>
        <source>SVN status is unavailable for this item.</source>
        <translation>无法获取此项的 SVN 状态。</translation>
    </message>
    <message>
        <source>SVN status changed; reopen the menu to retry.</source>
        <translation>SVN 状态已变化。请重新打开菜单后再试。</translation>
    </message>
    <message>
        <source>Subversion: add, commit, revert, remove and update. Use SVN Actions for changelists, branches, conflict resolution and patches.</source>
        <translation>Subversion 支持添加、提交、还原、移除和更新。使用“SVN 操作”管理变更列表、分支、冲突和补丁。</translation>
    </message>
    <message>
        <source>SVN working-copy change</source>
        <translation>SVN 工作副本更改</translation>
    </message>
    <message>
        <source>SVN working-copy deletion</source>
        <translation>SVN 工作副本删除</translation>
    </message>
    <message>
        <source>Importing the project file set…</source>
        <translation>正在导入工程文件集…</translation>
    </message>
    <message>
        <source>Module tree preparation cancelled.</source>
        <translation>已取消准备模块树。</translation>
    </message>
    <message>
        <source>Preparing the module tree…</source>
        <translation>正在准备模块树…</translation>
    </message>
    <message>
        <source> · no filelist (tools use the open file)</source>
        <translation> · 未导入文件清单（工具仅处理当前打开的文件）</translation>
    </message>
    <message>
        <source>No filelist — import a .f filelist (Project ▸ Import Filelist…) to build the module tree; until then every tool works on the open file.</source>
        <translation>未导入文件清单。请通过“工程 ▸ 导入 filelist…”导入 .f 文件以构建模块树。在此之前，工具仅处理当前打开的文件。</translation>
    </message>
    <message>
        <source>No filelist — import a .f filelist (Project ▸ Import Filelist…) to build the project; until then every tool works on the open file only</source>
        <translation>未导入文件清单。请通过“工程 ▸ 导入 filelist…”导入 .f 文件以构建工程。在此之前，工具仅处理当前打开的文件。</translation>
    </message>
    <message>
        <source>unversioned</source>
        <translation>未纳入版本控制</translation>
    </message>
    <message>
        <source>Trace Driver</source>
        <translation>追踪驱动</translation>
    </message>
    <message>
        <source>Trace Load</source>
        <translation>追踪负载</translation>
    </message>
    <message>
        <source>Show Driver Chain</source>
        <translation>查看驱动链</translation>
    </message>
    <message>
        <source>Show Load Chain</source>
        <translation>查看负载链</translation>
    </message>
    <message>
        <source>Import a project file list to trace signals.</source>
        <translation>请先导入工程文件清单，再追踪信号。</translation>
    </message>
    <message>
        <source>Signal tracing needs an expanded project file list.</source>
        <translation>信号追踪需要已展开的工程文件清单。</translation>
    </message>
    <message>
        <source>Signal tracing requires the slang compiler. Check Preferences → Tools.</source>
        <translation>信号追踪需要 slang 编译器。请检查“首选项 → 工具”。</translation>
    </message>
    <message>
        <source>Open a Verilog or SystemVerilog file to trace signals.</source>
        <translation>请打开 Verilog 或 SystemVerilog 文件以追踪信号。</translation>
    </message>
    <message>
        <source>Save this file before tracing signals.</source>
        <translation>请先保存此文件，再追踪信号。</translation>
    </message>
    <message>
        <source>Project inputs changed. Run the trace again.</source>
        <translation>工程输入已更改，请重新追踪。</translation>
    </message>
    <message>
        <source>Place the cursor on a signal identifier.</source>
        <translation>请将光标放在信号标识符上。</translation>
    </message>
    <message>
        <source>Could not start signal tracing. %1</source>
        <translation>无法启动信号追踪。%1</translation>
    </message>
    <message>
        <source>Analyzing project signals with slang…</source>
        <translation>正在使用 slang 分析工程信号…</translation>
    </message>
    <message>
        <source>Signal tracing failed. %1</source>
        <translation>信号追踪失败。%1</translation>
    </message>
    <message>
        <source>Signal trace discarded because the editor position changed.</source>
        <translation>编辑器位置已改变，已丢弃追踪结果。</translation>
    </message>
    <message>
        <source>No elaborated signal at the cursor.</source>
        <translation>光标处没有展开的信号。</translation>
    </message>
    <message>
        <source>No drivers found.</source>
        <translation>未找到驱动。</translation>
    </message>
    <message>
        <source>No loads found.</source>
        <translation>未找到负载。</translation>
    </message>
    <message>
        <source>Signal instance</source>
        <translation>信号实例</translation>
    </message>
    <message>
        <source>Connection</source>
        <translation>连接</translation>
    </message>
    <message>
        <source>Source</source>
        <translation>源位置</translation>
    </message>
    <message>
        <source>Jump to Source</source>
        <translation>跳转到源位置</translation>
    </message>
    <message>
        <source> · Cycle</source>
        <translation> · 循环</translation>
    </message>
    <message>
        <source>Stopped at hop %1. Showing %2 endpoints at this hop. More endpoints exist.</source>
        <translation>追踪在第 %1 跳停止。本跳显示 %2 个端点，还有更多端点。</translation>
    </message>
    <message>
        <source>Stopped at hop %1 because it has more than 10 endpoints. All endpoints at this hop are shown.</source>
        <translation>第 %1 跳的端点超过 10 个，追踪在此停止。本跳端点已全部显示。</translation>
    </message>
    <message>
        <source>Stopped at hop %1. Jump to an endpoint and run the chain again to continue.</source>
        <translation>追踪在第 %1 跳停止。跳转到端点后重新运行链追踪，即可继续。</translation>
    </message>
    <message>
        <source>Showing %1 endpoints. More endpoints exist.</source>
        <translation>已显示 %1 个端点，还有更多端点。</translation>
    </message>
    <message>
        <source>The trace result is incomplete.</source>
        <translation>追踪结果不完整。</translation>
    </message>
    <message>
        <source>More signal instances match this source position.</source>
        <translation>还有其他信号实例与此源位置匹配。</translation>
    </message>
    <message>
        <source>Opening the workbench…</source>
        <translation>正在打开工作台…</translation>
    </message>
    <message>
        <source>Startup in progress</source>
        <translation>正在启动</translation>
    </message>
    <message>
        <source>No text at this position</source>
        <translation>此位置没有文本</translation>
    </message>
    <message>
        <location filename="../src/app/theme_manager.cpp" line="198"/>
        <source>unknown UI theme '%1'</source>
        <translation>未知界面主题“%1”</translation>
    </message>
    <message>
        <location filename="../src/app/theme_manager.cpp" line="208"/>
        <source>cannot apply a UI theme without a QApplication</source>
        <translation>没有 QApplication 实例，无法应用界面主题</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="334"/>
        <location filename="../src/app/editor_provider.h" line="125"/>
        <location filename="../src/editor/kernel/document_io.cpp" line="29"/>
        <location filename="../src/editor/kernel/ktexteditor_provider.cpp" line="156"/>
        <source>cannot open %1: not a regular file</source>
        <translation>无法打开 %1：不是常规文件</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="359"/>
        <location filename="../src/workspace/search/search_jump_target.cpp" line="126"/>
        <source>cannot open %1</source>
        <translation>无法打开 %1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="524"/>
        <source>Empty state: no project open. This panel stays usable and empty.</source>
        <translation>空状态：未打开工程。此面板保持可用但为空。</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="525"/>
        <source>Empty state: nothing to show for this project yet.</source>
        <translation>空状态：此工程暂无可显示内容。</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="527"/>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="528"/>
        <source>Files</source>
        <translation>文件</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="528"/>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="143"/>
        <source>Search</source>
        <translation>搜索</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="529"/>
        <source>Terminal</source>
        <translation>终端</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="530"/>
        <source>Source Control</source>
        <translation>版本控制</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="534"/>
        <source>Outline</source>
        <translation>大纲</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="678"/>
        <source>Project Lint</source>
        <translation>工程 LINT</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="738"/>
        <location filename="../src/app/file_dialog_filters_selftest.cpp" line="382"/>
        <location filename="../src/app/file_dialog_filters_selftest.cpp" line="417"/>
        <source>Open File</source>
        <translation>打开文件</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1330"/>
        <source>Verilog/SystemVerilog (*.v *.sv *.svh *.vh);;All Files (*)</source>
        <translation>Verilog/SystemVerilog (*.v *.sv *.svh *.vh);;所有文件 (*)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="883"/>
        <source>About VEdit</source>
        <translation>关于 VEdit</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="884"/>
        <source>VEdit application shell (app-shell lane).

Editor provider: %1
Theme: %2
Panes: %3
State: %4
Diagnostics: %5</source>
        <translation>VEdit 应用外壳（app-shell lane）。

编辑器提供方：%1
主题：%2
窗格：%3
状态：%4
诊断：%5</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1119"/>
        <source>session mentions unknown panel &apos;%1&apos;</source>
        <translation>会话提到未知面板“%1”</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1143"/>
        <source>theme fallback: %1</source>
        <translation>主题回退：%1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1194"/>
        <source>dock layout could not be restored (KTextEditor/version mismatch?)</source>
        <translation>无法恢复停靠布局（KTextEditor/版本不匹配？）</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1200"/>
        <source>editor layout: %1</source>
        <translation>编辑器布局：%1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1211"/>
        <source>window geometry could not be restored</source>
        <translation>无法恢复窗口几何</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1245"/>
        <source>Save failed: %1</source>
        <translation>保存失败：%1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1252"/>
        <location filename="../src/app/app_shell.cpp" line="1315"/>
        <source>no active editor pane</source>
        <translation>没有活动的编辑器窗格</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1263"/>
        <location filename="../src/app/app_shell.cpp" line="1351"/>
        <source>the editor provider refused the save</source>
        <translation>编辑器 provider 拒绝了保存</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1293"/>
        <source>Save As refused (headless): %1 exists and cannot be overwritten without confirmation</source>
        <translation>另存为已被拒绝（无界面）：%1 已存在，未经确认无法覆盖</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1309"/>
        <source>Save As failed: %1</source>
        <translation>另存为失败：%1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1579"/>
        <source>VEdit — %1[*]</source>
        <translation>VEdit — %1[*]</translation>
    </message>
    <message>
        <location filename="../src/app/command_registry.cpp" line="37"/>
        <source>cannot read shortcut store %1</source>
        <translation>无法读取快捷键存储 %1</translation>
    </message>
    <message>
        <location filename="../src/app/command_registry.cpp" line="45"/>
        <source>invalid shortcut store %1: %2</source>
        <translation>无效快捷键存储 %1：%2</translation>
    </message>
    <message>
        <location filename="../src/app/command_registry.cpp" line="87"/>
        <source>cannot create shortcut store directory %1</source>
        <translation>无法创建快捷键存储目录 %1</translation>
    </message>
    <message>
        <location filename="../src/app/command_registry.cpp" line="102"/>
        <source>cannot write shortcut store %1</source>
        <translation>无法写入快捷键存储 %1</translation>
    </message>
    <message>
        <location filename="../src/app/command_registry.cpp" line="109"/>
        <source>cannot commit shortcut store %1</source>
        <translation>无法提交快捷键存储 %1</translation>
    </message>
    <message>
        <location filename="../src/app/command_registry.cpp" line="400"/>
        <source>no shortcut store configured</source>
        <translation>未配置快捷键存储</translation>
    </message>
    <message>
        <location filename="../src/app/editor_area.cpp" line="253"/>
        <source>active</source>
        <translation>活动</translation>
    </message>
    <message>
        <location filename="../src/app/editor_area.cpp" line="260"/>
        <source>Close Pane</source>
        <translation>关闭窗格</translation>
    </message>
    <message>
        <location filename="../src/app/editor_area.cpp" line="412"/>
        <source>No editor provider connected.</source>
        <translation>未连接编辑器 provider。</translation>
    </message>
    <message>
        <location filename="../src/app/editor_area.cpp" line="441"/>
        <source>Close File</source>
        <translation>关闭文件</translation>
    </message>
    <message>
        <location filename="../src/app/editor_area.cpp" line="900"/>
        <source>open: the pane has no editor provider</source>
        <translation>打开：窗格没有编辑器 provider</translation>
    </message>
    <message>
        <location filename="../src/app/editor_area.cpp" line="1947"/>
        <source>leaf node without pane id</source>
        <translation>叶子节点缺少窗格 id</translation>
    </message>
    <message>
        <location filename="../src/app/editor_area.cpp" line="1986"/>
        <source>split node without a valid orientation</source>
        <translation>分割节点缺少有效方向</translation>
    </message>
    <message>
        <location filename="../src/app/editor_area.cpp" line="1994"/>
        <source>split node needs two object children</source>
        <translation>分割节点需要两个对象子节点</translation>
    </message>
    <message>
        <location filename="../src/app/editor_area.cpp" line="2014"/>
        <source>unknown layout node type &apos;%1&apos;</source>
        <translation>未知布局节点类型“%1”</translation>
    </message>
    <message>
        <location filename="../src/app/editor_area.cpp" line="2038"/>
        <source>layout has no root object</source>
        <translation>布局没有根对象</translation>
    </message>
    <message>
        <location filename="../src/app/editor_area.cpp" line="2058"/>
        <source>layout parse failed</source>
        <translation>布局解析失败</translation>
    </message>
    <message>
        <location filename="../src/app/editor_provider.cpp" line="24"/>
        <source>demo editor (shell placeholder)</source>
        <translation>演示编辑器（外壳占位）</translation>
    </message>
    <message>
        <location filename="../src/app/editor_provider.h" line="132"/>
        <location filename="../src/editor/kernel/document_io.cpp" line="36"/>
        <location filename="../src/workspace/project/project_state.cpp" line="164"/>
        <source>cannot read %1: %2</source>
        <translation>无法读取 %1：%2</translation>
    </message>
    <message>
        <location filename="../src/app/editor_provider.h" line="259"/>
        <location filename="../src/workspace/project/project_state.cpp" line="203"/>
        <source>cannot write %1: %2</source>
        <translation>无法写入 %1：%2</translation>
    </message>
    <message>
        <location filename="../src/app/main.cpp" line="939"/>
        <source>search panel from a registered factory</source>
        <translation>来自已注册工厂的搜索面板</translation>
    </message>
    <message>
        <location filename="../src/app/main.cpp" line="1193"/>
        <location filename="../src/app/main.cpp" line="1196"/>
        <source>Save failed</source>
        <translation>保存失败</translation>
    </message>
    <message>
        <location filename="../src/app/main.cpp" line="1855"/>
        <source>VEdit application shell (Qt6/KTextEditor rewrite).</source>
        <translation>VEdit 应用外壳（Qt6/KTextEditor 重写版）。</translation>
    </message>
    <message>
        <location filename="../src/app/main.cpp" line="1862"/>
        <source>Directory for session.json and shortcuts.json.</source>
        <translation>session.json 与 shortcuts.json 的目录。</translation>
    </message>
    <message>
        <location filename="../src/app/main.cpp" line="1866"/>
        <source>KSyntaxHighlighting theme name.</source>
        <translation>KSyntaxHighlighting 主题名称。</translation>
    </message>
    <message>
        <location filename="../src/app/main.cpp" line="1880"/>
        <source>Capture split-state screenshots into this directory and exit.</source>
        <translation>把分屏状态截图保存到该目录后退出。</translation>
    </message>
    <message>
        <location filename="../src/app/main.cpp" line="1883"/>
        <source>Ignore an existing session file at startup.</source>
        <translation>启动时忽略已有的会话文件。</translation>
    </message>
    <message>
        <location filename="../src/app/main.cpp" line="1884"/>
        <source>Keep the window for this many ms.</source>
        <translation>让窗口保持该毫秒数。</translation>
    </message>
    <message>
        <location filename="../src/app/main.cpp" line="2045"/>
        <source>Use &amp;tree-sitter parsing</source>
        <translation>使用 &amp;tree-sitter 解析</translation>
    </message>
    <message>
        <location filename="../src/app/panel_registry.cpp" line="49"/>
        <source>Empty state: no project / no data.</source>
        <translation>空状态：无工程 / 无数据。</translation>
    </message>
    <message>
        <location filename="../src/app/session_store.cpp" line="227"/>
        <source>cannot read session %1</source>
        <translation>无法读取会话 %1</translation>
    </message>
    <message>
        <location filename="../src/app/session_store.cpp" line="235"/>
        <source>invalid session %1: %2</source>
        <translation>无效会话 %1：%2</translation>
    </message>
    <message>
        <location filename="../src/app/session_store.cpp" line="247"/>
        <source>cannot create session directory %1</source>
        <translation>无法创建会话目录 %1</translation>
    </message>
    <message>
        <location filename="../src/app/session_store.cpp" line="254"/>
        <source>cannot write session %1</source>
        <translation>无法写入会话 %1</translation>
    </message>
    <message>
        <location filename="../src/app/session_store.cpp" line="261"/>
        <source>cannot commit session %1</source>
        <translation>无法提交会话 %1</translation>
    </message>
    <message>
        <location filename="../src/app/theme_manager.cpp" line="88"/>
        <source>unknown theme &apos;%1&apos; (or not loaded by KSyntaxHighlighting)</source>
        <translation>未知主题“%1”（或未被 KSyntaxHighlighting 加载）</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_backend.cpp" line="25"/>
        <source>the Rust service reported no detail</source>
        <translation>Rust 服务未报告细节</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_backend.cpp" line="178"/>
        <source>unavailable (no Rust service in this build)</source>
        <translation>不可用（此构建没有 Rust 服务）</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/atomic_save.cpp" line="69"/>
        <source>cannot save %1: directory %2 does not exist</source>
        <translation>无法保存 %1：目录 %2 不存在</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/atomic_save.cpp" line="73"/>
        <source>cannot save %1: directory %2 is not writable</source>
        <translation>无法保存 %1：目录 %2 不可写</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/atomic_save.cpp" line="94"/>
        <source>cannot create the temporary file %1: %2</source>
        <translation>无法创建临时文件 %1：%2</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/atomic_save.cpp" line="143"/>
        <source>directory fsync not supported here (%1); the rename is complete</source>
        <translation>此处不支持目录 fsync（%1）；重命名已完成</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/atomic_save.cpp" line="154"/>
        <source>cannot open the directory for fsync: %1</source>
        <translation>无法打开目录以执行 fsync：%1</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/document_io.cpp" line="22"/>
        <source>openFile: no document</source>
        <translation>openFile：没有文档</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/document_io.cpp" line="43"/>
        <source>cannot open %1: it looks like a binary file</source>
        <translation>无法打开 %1：它看起来是二进制文件</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/document_io.cpp" line="73"/>
        <source>cannot open %1: the editor could not load the file</source>
        <translation>无法打开 %1：编辑器无法加载该文件</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/document_io.cpp" line="104"/>
        <source>KTextEditor::Editor::createDocument() returned null</source>
        <translation>KTextEditor::Editor::createDocument() 返回空</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/document_io.cpp" line="128"/>
        <source>setText: no document</source>
        <translation>setText：没有文档</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/document_io.cpp" line="134"/>
        <source>KTextEditor::Document::setText() failed</source>
        <translation>KTextEditor::Document::setText() 失败</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/document_io.cpp" line="195"/>
        <source>saveAtomic: the document has no file path</source>
        <translation>saveAtomic：文档没有文件路径</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="135"/>
        <source>find: no document</source>
        <translation>查找：没有文档</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="139"/>
        <source>find: the pattern is empty</source>
        <translation>查找：模式为空</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="256"/>
        <source>replace-all replaced %1 of %2 matches</source>
        <translation>全部替换：已替换 %2 个匹配中的 %1 个</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/goto_line.cpp" line="13"/>
        <source>goto-line: no view/document</source>
        <translation>跳转到行：没有视图/文档</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/goto_line.cpp" line="19"/>
        <source>goto-line: the document has no lines</source>
        <translation>跳转到行：文档没有行</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/goto_line.cpp" line="32"/>
        <source>goto-line: setCursorPosition(%1) failed</source>
        <translation>跳转到行：setCursorPosition(%1) 失败</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/goto_line.cpp" line="38"/>
        <source>goto-line: cursor landed at %1:%2 instead of %3:0</source>
        <translation>跳转到行：光标落在 %1:%2，而非 %3:0</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/highlight_diagnosis.cpp" line="154"/>
        <source>repository-definition %1</source>
        <translation>仓库定义 %1</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/highlight_diagnosis.cpp" line="159"/>
        <source>definitionForName(Verilog): %1</source>
        <translation>definitionForName(Verilog)：%1</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/highlight_diagnosis.cpp" line="160"/>
        <source>definitionForName(SystemVerilog): %1</source>
        <translation>definitionForName(SystemVerilog)：%1</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/highlight_diagnosis.cpp" line="161"/>
        <source>definitionForFileName(top.v): %1</source>
        <translation>definitionForFileName(top.v)：%1</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/highlight_diagnosis.cpp" line="163"/>
        <source>definitionForFileName(top.sv): %1</source>
        <translation>definitionForFileName(top.sv)：%1</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/highlight_mode.cpp" line="129"/>
        <source>no document to highlight</source>
        <translation>没有要高亮的文档</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/highlight_mode.cpp" line="136"/>
        <source>no syntax definition for %1</source>
        <translation>%1 没有语法定义</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/highlight_mode.cpp" line="161"/>
        <source>KTextEditor::Document::setHighlightingMode(&apos;%1&apos;) failed</source>
        <translation>KTextEditor::Document::setHighlightingMode(&apos;%1&apos;) 失败</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/highlight_mode.cpp" line="168"/>
        <source>the document reports highlighting mode &apos;%1&apos; instead of &apos;%2&apos;</source>
        <translation>文档报告的高亮模式为“%1”，而非“%2”</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/ktexteditor_provider.cpp" line="78"/>
        <source>KTextEditor (edit-core)</source>
        <translation>KTextEditor（编辑内核）</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/ktexteditor_provider.cpp" line="318"/>
        <source>save: the document has no file path yet</source>
        <translation>保存：文档尚无文件路径</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/multi_cursor.cpp" line="160"/>
        <location filename="../src/editor/kernel/multi_cursor.cpp" line="329"/>
        <source>multi-cursor: no view</source>
        <translation>多光标：没有视图</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/multi_cursor.cpp" line="164"/>
        <location filename="../src/editor/kernel/multi_cursor.cpp" line="198"/>
        <location filename="../src/editor/kernel/multi_cursor.cpp" line="241"/>
        <source>multi-cursor: no positions given</source>
        <translation>多光标：未提供位置</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/multi_cursor.cpp" line="171"/>
        <source>multi-cursor: asked for %1 cursors, the view reports %2</source>
        <translation>多光标：请求 %1 个光标，视图报告 %2 个</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/multi_cursor.cpp" line="194"/>
        <location filename="../src/editor/kernel/multi_cursor.cpp" line="237"/>
        <source>multi-cursor: no document</source>
        <translation>多光标：没有文档</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/multi_cursor.cpp" line="219"/>
        <source>multi-cursor: inserted at %1 of %2 cursors</source>
        <translation>多光标：已在 %2 个光标中的 %1 个处插入</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/multi_cursor.cpp" line="334"/>
        <source>multi-cursor: View::insertText() failed</source>
        <translation>多光标：View::insertText() 失败</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/multi_cursor.cpp" line="805"/>
        <source>Go to Definition is unavailable here: %1 - Ctrl+click now behaves like a plain click</source>
        <translation>此处无法转到定义：%1——Ctrl+click 现在与普通单击相同</translation>
    </message>
    <message>
        <location filename="../src/workspace/breadcrumb/syntax_breadcrumb_source.cpp" line="26"/>
        <location filename="../src/workspace/breadcrumb/syntax_breadcrumb_source.cpp" line="50"/>
        <source>no provider for grammar &apos;%1&apos;</source>
        <translation>语法“%1”没有 provider</translation>
    </message>
    <message>
        <location filename="../src/workspace/breadcrumb/syntax_breadcrumb_source.cpp" line="57"/>
        <source>parse returned no tree</source>
        <translation>解析未返回语法树</translation>
    </message>
    <message>
        <location filename="../src/syntax/kde/ksyntax_data.cpp" line="169"/>
        <source>private syntax directory missing: %1/syntax (set VEDIT_SYNTAX_DIR)</source>
        <translation>私有语法目录缺失：%1/syntax（设置 VEDIT_SYNTAX_DIR）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_controller.cpp" line="253"/>
        <source>no effective file set</source>
        <translation>没有有效文件集</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_controller.cpp" line="259"/>
        <source>reparsing %1 file(s)</source>
        <translation>正在重新解析 %1 个文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_controller.cpp" line="347"/>
        <location filename="../src/workspace/diagnostics/ffi_backends.cpp" line="897"/>
        <source>no LSP backend in this build</source>
        <translation>此构建没有 LSP 后端</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_controller.cpp" line="357"/>
        <source>LSP backend is not configured (no workspace root)</source>
        <translation>LSP 后端未配置（无工作区根目录）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_controller.cpp" line="365"/>
        <source>session started over %1 file(s)</source>
        <translation>会话已在 %1 个文件上启动</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_controller.cpp" line="383"/>
        <source>no SLANG backend in this build</source>
        <translation>此构建没有 SLANG 后端</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_controller.cpp" line="478"/>
        <source>the LSP session did not start</source>
        <translation>LSP 会话未启动</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_controller.cpp" line="500"/>
        <source>no SLANG backend</source>
        <translation>没有 SLANG 后端</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_controller.cpp" line="771"/>
        <source>no navigation request in flight</source>
        <translation>没有进行中的导航请求</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_context_menu.cpp" line="36"/>
        <source>Ask %1 for the definition at the cursor and jump to it</source>
        <translation>请 %1 给出光标处的定义并跳转过去</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_context_menu.cpp" line="38"/>
        <source>Ask %1 for the references at the cursor and report their count</source>
        <translation>请 %1 列出光标处的引用并报告数量</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_context_menu.cpp" line="41"/>
        <source>Ask %1 for a rename preview of the symbol at the cursor</source>
        <translation>请 %1 给出光标处符号的重命名预览</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_context_menu.cpp" line="44"/>
        <source>Run the external verible-verilog-format over this document (one undoable edit)</source>
        <translation>对本文件运行外部 verible-verilog-format（一次可撤销的编辑）</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_context_menu.cpp" line="47"/>
        <source>Ask %1 for a hover at the cursor (no hover request path exists in this build)</source>
        <translation>请 %1 给出光标处的悬停信息（此构建没有悬停请求路径）</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_context_menu.cpp" line="51"/>
        <source>Move the cursor to the next diagnostic of this file (F8)</source>
        <translation>将光标移到本文件的下一条诊断（F8）</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_context_menu.cpp" line="53"/>
        <source>Move the cursor to the previous diagnostic of this file (Shift+F8)</source>
        <translation>将光标移到本文件的上一条诊断（Shift+F8）</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_context_menu.cpp" line="199"/>
        <source>Language Server</source>
        <translation>语言服务器</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_context_menu.cpp" line="211"/>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="81"/>
        <source>Diagnostics</source>
        <translation>诊断</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="239"/>
        <source>no problems reported for %1 — edit or save it to run the analysis again</source>
        <translation>未报告问题：%1——编辑或保存文件以重新运行分析</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="243"/>
        <source>open a file to start the analysis, or open a project folder and run Lint project</source>
        <translation>打开一个文件以开始分析，或打开工程文件夹并运行“工程 lint”</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="247"/>
        <source>No diagnostics — the diagnostics backend is missing (%1); %2.</source>
        <translation>没有诊断——缺少诊断后端（%1）；%2。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="250"/>
        <source>No diagnostics — %1.</source>
        <translation>没有诊断——%1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="282"/>
        <source>no diagnostics controller</source>
        <translation>没有诊断控制器</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="297"/>
        <source>%1 — analyzed %2 (%3): %4 diagnostic(s)</source>
        <translation>%1——已分析 %2（%3）：%4 条诊断</translation>
    </message>
    <message>
        <source>%1 — %2</source>
        <translation>%1——%2</translation>
    </message>
    <message>
        <source>%1 — session FAILED (restarts %2): %3</source>
        <translation>%1——语言服务会话失败（重启 %2 次）：%3</translation>
    </message>
    <message>
        <source>the language server did not analyse this file — no build context / no response / the session failed</source>
        <translation>语言服务未分析此文件，可能缺少构建上下文、服务无响应或会话失败</translation>
    </message>
    <message>
        <source>the language server session failed — %1</source>
        <translation>语言服务会话失败——%1</translation>
    </message>
    <message>
        <source>Not analysed — the language server produced no symbols and no diagnostics for this file (no build context / no response / the session failed).</source>
        <translation>未分析——语言服务未返回此文件的符号或诊断（可能缺少构建上下文、服务无响应或会话失败）。</translation>
    </message>
    <message>
        <source>%1 — Source outline only (project diagnostics unavailable). %2</source>
        <translation>%1——仅显示源码大纲（无法进行实时工程诊断）。%2</translation>
    </message>
    <message>
        <source>%1 — Slang skipped part of the project library. Diagnostics may be incomplete. %2</source>
        <translation>%1——Slang 跳过了部分工程库定义，诊断结果可能不完整。%2</translation>
    </message>
    <message>
        <source>Slang could not read the ordered macro providers: %1</source>
        <translation>Slang 无法按顺序读取宏定义来源：%1</translation>
    </message>
    <message>
        <source>Could not write the Slang command file: %1</source>
        <translation>无法写入 Slang 命令文件：%1</translation>
    </message>
    <message>
        <source>Slang timed out after %1 seconds</source>
        <translation>Slang 在 %1 秒后超时</translation>
    </message>
    <message>
        <source>Slang exited with code %1</source>
        <translation>Slang 以退出码 %1 结束</translation>
    </message>
    <message>
        <source>Slang could not prepare source-local compilation options</source>
        <translation>Slang 无法准备当前源文件的编译选项</translation>
    </message>
    <message>
        <source>analysis is starting</source>
        <translation>正在开始分析</translation>
    </message>
    <message>
        <source>Waiting for the imported project files</source>
        <translation>正在等待导入的工程文件</translation>
    </message>
    <message>
        <source>Waiting for the project module catalog</source>
        <translation>正在等待工程模块目录</translation>
    </message>
    <message>
        <source>The project module catalog failed. Slang is checking only the current file.</source>
        <translation>工程模块目录生成失败。Slang 仅检查当前文件。</translation>
    </message>
    <message>
        <source>not analysed yet: the editor buffer has unsaved changes</source>
        <translation>未保存的编辑尚未分析，正在等待实时检查结果</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="302"/>
        <source>editor buffer, not saved yet</source>
        <translation>编辑器缓冲区，尚未保存</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="326"/>
        <source>No symbols — the outline backend is missing (%1). See the status line above for the one-line fix.</source>
        <translation>没有符号——缺少大纲后端（%1）。上方状态行给出一行修复方法。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="331"/>
        <source>No symbols yet for %1 — analysis is starting, or this file has no structure.</source>
        <translation>%1 暂无符号——分析正在启动，或该文件没有结构。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="336"/>
        <source>No symbols yet — open a file; analysis starts automatically.</source>
        <translation>暂无符号——打开一个文件，分析会自动开始。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="394"/>
        <source>Errors: %1 · Warnings: %2 · Information: %3</source>
        <translation>错误：%1 · 警告：%2 · 信息：%3</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="400"/>
        <source>&lt;span style=&apos;color:%1&apos;&gt;&lt;b&gt;Errors: %2&lt;/b&gt;&lt;/span&gt;&amp;nbsp;&amp;nbsp;&lt;span style=&apos;color:%3&apos;&gt;&lt;b&gt;Warnings: %4&lt;/b&gt;&lt;/span&gt;&amp;nbsp;&amp;nbsp;&lt;span style=&apos;color:%5&apos;&gt;Information: %6&lt;/span&gt;</source>
        <translation>&lt;span style=&apos;color:%1&apos;&gt;&lt;b&gt;错误: %2&lt;/b&gt;&lt;/span&gt;&amp;nbsp;&amp;nbsp;&lt;span style=&apos;color:%3&apos;&gt;&lt;b&gt;警告: %4&lt;/b&gt;&lt;/span&gt;&amp;nbsp;&amp;nbsp;&lt;span style=&apos;color:%5&apos;&gt;信息: %6&lt;/span&gt;</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="431"/>
        <source>%1:%2:%3 — %4</source>
        <translation>%1:%2:%3——%4</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_hint.cpp" line="31"/>
        <source>Verible stopped at a macro preprocessing error — the real syntax error (for example a missing semicolon) is hidden. Switch the LSP backend to slang in Preferences → Tools to see it.</source>
        <translation>Verible 卡在宏预处理错误上——真正的语法错误（例如缺少分号）被掩盖了。请在 Preferences → Tools 把 LSP 后端切到 slang 查看。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_selftest.cpp" line="554"/>
        <location filename="../src/workspace/diagnostics/selftests/diagnostics_product_seam.cpp" line="160"/>
        <location filename="../src/workspace/diagnostics/toolchain_selftest.cpp" line="152"/>
        <location filename="../src/workspace/diagnostics/toolchain_ux_selftest.cpp" line="124"/>
        <source>Diagnostics unavailable</source>
        <translation>诊断不可用</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/ffi_backends.cpp" line="205"/>
        <location filename="../src/workspace/diagnostics/ffi_backends.cpp" line="591"/>
        <location filename="../src/workspace/module_tree/catalog_client.cpp" line="262"/>
        <source>the Rust service handle could not be created</source>
        <translation>无法创建 Rust 服务句柄</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/ffi_backends.cpp" line="256"/>
        <location filename="../src/workspace/diagnostics/ffi_backends.cpp" line="332"/>
        <source>no LSP session</source>
        <translation>没有 LSP 会话</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/ffi_backends.cpp" line="352"/>
        <source>no LSP request to poll</source>
        <translation>没有可轮询的 LSP 请求</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/ffi_backends.cpp" line="642"/>
        <source>the SLANG job id does not fit the backend ticket type</source>
        <translation>SLANG 作业 id 不适合后端凭据类型</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/ffi_backends.cpp" line="652"/>
        <source>no SLANG ticket to poll</source>
        <translation>没有可轮询的 SLANG 凭据</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/selftests/diagnostics_product_seam.cpp" line="103"/>
        <source>no temporary directory</source>
        <translation>没有临时目录</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/selftests/diagnostics_product_seam.cpp" line="181"/>
        <source>: 0 diagnostic(s)</source>
        <translation>：0 条诊断</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_kind.cpp" line="54"/>
        <source>File list</source>
        <translation>文件列表</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="34"/>
        <source>the folder &apos;%1&apos; is not writable</source>
        <translation>文件夹“%1”不可写</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="67"/>
        <source>Name must not be empty</source>
        <translation>名称不能为空</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="70"/>
        <source>&apos;%1&apos; is a reserved name</source>
        <translation>“%1”是保留名称</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="73"/>
        <source>Name must not contain a path separator</source>
        <translation>名称不能包含路径分隔符</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="76"/>
        <source>Name must not contain a NUL character</source>
        <translation>名称不能包含 NUL 字符</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="79"/>
        <source>Name is longer than the 255-byte filesystem limit</source>
        <translation>名称超过文件系统的 255 字节限制</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="97"/>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="124"/>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="155"/>
        <source>A file or folder named %1 already exists</source>
        <translation>名为 %1 的文件或文件夹已存在</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="108"/>
        <source>Could not create file %1</source>
        <translation>无法创建文件 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="131"/>
        <source>Could not create folder %1</source>
        <translation>无法创建文件夹 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="146"/>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="181"/>
        <source>&apos;%1&apos; no longer exists</source>
        <translation>“%1”已不存在</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="169"/>
        <source>Could not rename %1 to %2</source>
        <translation>无法把 %1 重命名为 %2</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="195"/>
        <source>the folder is not empty</source>
        <translation>文件夹不为空</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_ops.cpp" line="203"/>
        <source>Could not delete %1</source>
        <translation>无法删除 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_model.cpp" line="91"/>
        <source>The folder &apos;%1&apos; does not exist.</source>
        <translation>文件夹“%1”不存在。</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_model.cpp" line="103"/>
        <location filename="../src/workspace/filetree/file_tree_model.cpp" line="463"/>
        <source>The folder &apos;%1&apos; cannot be read (permission denied).</source>
        <translation>无法读取文件夹“%1”（权限被拒绝）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_model.cpp" line="182"/>
        <source>Files imported through a .f filelist; they live outside this folder tree</source>
        <translation>通过 .f filelist 导入的文件；它们位于此目录树之外</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_model.cpp" line="460"/>
        <source>permission denied: %1</source>
        <translation>权限被拒绝：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_model.cpp" line="722"/>
        <source>From filelist (%1)</source>
        <translation>来自 filelist（%1）</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="55"/>
        <source>Open...</source>
        <translation>打开…</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="56"/>
        <source>Open a folder</source>
        <translation>打开文件夹</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="59"/>
        <source>New File</source>
        <translation>新建文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="60"/>
        <source>Create a file here (Ctrl+N)</source>
        <translation>在此创建文件 (Ctrl+N)</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="63"/>
        <source>New Folder</source>
        <translation>新建文件夹</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="64"/>
        <source>Create a folder here (Ctrl+Shift+N)</source>
        <translation>在此创建文件夹 (Ctrl+Shift+N)</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="68"/>
        <source>Rename the selection (F2)</source>
        <translation>重命名所选内容 (F2)</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="71"/>
        <location filename="../src/workspace/project/project_variables_dialog.cpp" line="125"/>
        <source>Delete</source>
        <translation>删除</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="72"/>
        <source>Delete the selection (Del)</source>
        <translation>删除所选内容 (Del)</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="75"/>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="92"/>
        <location filename="../src/workspace/project/project_panel.cpp" line="178"/>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="146"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="767"/>
        <source>Refresh</source>
        <translation>刷新</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="76"/>
        <source>Re-read the folder from disk (F5)</source>
        <translation>从磁盘重新读取文件夹 (F5)</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="79"/>
        <source>Collapse</source>
        <translation>折叠</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="80"/>
        <source>Collapse every expanded folder</source>
        <translation>折叠所有已展开的文件夹</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="176"/>
        <source>Cannot read &apos;%1&apos;: %2</source>
        <translation>无法读取“%1”：%2</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="206"/>
        <source>Opened &apos;%1&apos;</source>
        <translation>已打开“%1”</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="268"/>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="270"/>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="300"/>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="302"/>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="487"/>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="506"/>
        <source>Open a folder first.</source>
        <translation>请先打开文件夹。</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="285"/>
        <source>Created file &apos;%1&apos; (%2)</source>
        <translation>已创建文件“%1”（%2）</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="317"/>
        <source>Created folder &apos;%1&apos;</source>
        <translation>已创建文件夹“%1”</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="327"/>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="329"/>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="356"/>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="358"/>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="525"/>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="544"/>
        <source>Select a file or folder first.</source>
        <translation>请先选择文件或文件夹。</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="346"/>
        <source>Renamed &apos;%1&apos; to &apos;%2&apos;</source>
        <translation>已将“%1”重命名为“%2”</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="363"/>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="548"/>
        <source>Cannot delete the folder that is open. Close it first.</source>
        <translation>无法删除已打开的文件夹。请先关闭它。</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="384"/>
        <source>Deleted &apos;%1&apos;</source>
        <translation>已删除“%1”</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="578"/>
        <source>Refreshed &apos;%1&apos;</source>
        <translation>已刷新“%1”</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="613"/>
        <source>%1 - %2</source>
        <translation>%1 - %2</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/filetree_integration.cpp" line="44"/>
        <location filename="../src/workspace/palette/palette_integration.cpp" line="191"/>
        <source>Cannot open %1: no active editor pane</source>
        <translation>无法打开 %1：没有活动的编辑器窗格</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/filetree_integration.cpp" line="48"/>
        <location filename="../src/workspace/palette/palette_integration.cpp" line="197"/>
        <source>Cannot open %1</source>
        <translation>无法打开 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/filetree_integration.cpp" line="57"/>
        <source>openFileInEditor: the application shell is not part of this build</source>
        <translation>openFileInEditor：此构建不包含应用外壳</translation>
    </message>
    <message>
        <location filename="../src/workspace/palette/command_palette.cpp" line="148"/>
        <source>Go to file…</source>
        <translation>转到文件…</translation>
    </message>
    <message>
        <location filename="../src/workspace/palette/command_palette.cpp" line="321"/>
        <source>No matching files</source>
        <translation>无匹配文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/palette/command_palette.cpp" line="418"/>
        <source>No project open — open a project root to jump between files.</source>
        <translation>未打开工程——打开工程根目录即可在文件间跳转。</translation>
    </message>
    <message>
        <location filename="../src/workspace/palette/command_palette.cpp" line="420"/>
        <source>No files indexed for this project yet.</source>
        <translation>此工程尚未索引文件。</translation>
    </message>
    <message>
        <location filename="../src/workspace/palette/command_palette.cpp" line="433"/>
        <location filename="../src/workspace/palette/palette_selftest.cpp" line="238"/>
        <source>No project</source>
        <translation>无工程</translation>
    </message>
    <message>
        <location filename="../src/workspace/palette/command_palette.cpp" line="438"/>
        <source>%1 files · type to filter · Enter to open</source>
        <translation>%1 个文件 · 输入以过滤 · Enter 打开</translation>
    </message>
    <message>
        <location filename="../src/workspace/palette/command_palette.cpp" line="440"/>
        <source>%1 of %2 files</source>
        <translation>第 %1 个，共 %2 个文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/palette/file_index.cpp" line="79"/>
        <source>no workspace root configured</source>
        <translation>未配置工作区根目录</translation>
    </message>
    <message>
        <location filename="../src/workspace/palette/file_index.cpp" line="86"/>
        <source>workspace root is not a directory: %1</source>
        <translation>工作区根目录不是目录：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/palette/palette_bench.cpp" line="101"/>
        <location filename="../src/workspace/project/project_state.cpp" line="196"/>
        <source>cannot create %1</source>
        <translation>无法创建 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/palette/palette_integration.cpp" line="99"/>
        <source>&amp;Go to File…</source>
        <translation>转到文件(&amp;G)…</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="146"/>
        <source>no project is open</source>
        <translation>未打开工程</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="415"/>
        <location filename="../src/workspace/project/project_selftest.cpp" line="363"/>
        <source>No project open</source>
        <translation>未打开工程</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="453"/>
        <source> (expanding…)</source>
        <translation>（展开中…）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="455"/>
        <source> (refresh failed)</source>
        <translation>（刷新失败）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="457"/>
        <source> (restored from last session)</source>
        <translation>（已从上次会话恢复）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="459"/>
        <source> (live)</source>
        <translation>（实时）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="594"/>
        <source>the project service did not answer in %1 ms</source>
        <translation>项目服务未在 %1 毫秒内响应</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="620"/>
        <source>the project job was rejected by the service</source>
        <translation>项目作业被服务拒绝</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="643"/>
        <source>the project service failed</source>
        <translation>项目服务失败</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="180"/>
        <source>Import Filelist…</source>
        <translation>导入 filelist…</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="183"/>
        <source>Add one or more .f filelists to the project file set</source>
        <translation>向工程文件集添加一个或多个 .f 文件清单</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="190"/>
        <source>Open a folder from the File Tree (or pass --project &lt;dir&gt;); the expanded file list, include dirs and defines appear here.</source>
        <translation>从文件树打开文件夹（或传入 --project &lt;dir&gt;）；展开后的文件列表、包含目录和宏定义会显示在这里。</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="197"/>
        <source>Filelists (0)</source>
        <translation>filelist（0）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="204"/>
        <source>Imported .f filelists; double-click to open one</source>
        <translation>已导入的 .f filelist；双击可打开</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="208"/>
        <source>Remove Selected Filelist</source>
        <translation>移除所选 filelist</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="214"/>
        <source>Files (0)</source>
        <translation>文件（0）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="220"/>
        <source>Double-click a file to open it (AC-7.4)</source>
        <translation>双击文件即可打开（AC-7.4）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="325"/>
        <source>Library files (-v) (0)</source>
        <translation>库文件 (-v)（0）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="332"/>
        <source>Library files (-v) resolved on demand; double-click to open</source>
        <translation>按需解析的库文件 (-v)；双击即可打开</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="335"/>
        <source>Library dirs (-y) (0)</source>
        <translation>库搜索目录 (-y)（0）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="342"/>
        <source>Library search directories (-y) searched for unresolved modules</source>
        <translation>用于按需查找未解析模块的库搜索目录 (-y)</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="260"/>
        <source>Include dirs (-I) (0)</source>
        <translation>包含目录 (-I)（0）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="269"/>
        <source>Defines (-D) (0)</source>
        <translation>宏定义 (-D)（0）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="278"/>
        <source>Variables (0)</source>
        <translation>变量（0）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="285"/>
        <source>Project variable table; wins over the environment</source>
        <translation>工程变量表；优先于环境变量</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="289"/>
        <source>Edit Variables…</source>
        <translation>编辑变量…</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="295"/>
        <source>Diagnostics (0)</source>
        <translation>诊断 (0)</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="353"/>
        <location filename="../src/workspace/project/project_panel.cpp" line="381"/>
        <source>No project model is attached</source>
        <translation>未附加工程模型</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="365"/>
        <source>Already imported: nothing changed (use Refresh to re-read an edited filelist)</source>
        <translation>已导入：内容未变化（修改过的文件清单请用「刷新」重新读取）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="369"/>
        <source>Imported %1 filelist%2</source>
        <translation>已导入 %1 个文件清单%2</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="385"/>
        <source>%1 is not an imported filelist</source>
        <translation>%1 不是已导入的 filelist</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="388"/>
        <source>Removed %1; the file set is being re-expanded</source>
        <translation>已移除 %1；正在重新展开文件集</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="423"/>
        <source>%1 unresolved filelist variable(s): %2</source>
        <translation>%1 个未解析的文件清单变量：%2</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="432"/>
        <source>Import completed with %1 unresolved variable(s); the affected .f lines stay listed below</source>
        <translation>导入完成，有 %1 个未解析变量；受影响的 .f 行仍列在下方</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="502"/>
        <source>Saved %1 variable(s); re-expanding</source>
        <translation>已保存 %1 个变量；正在重新展开</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="445"/>
        <source>Open a folder before editing variables</source>
        <translation>请先打开文件夹再编辑变量</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="497"/>
        <source>Project variables unchanged</source>
        <translation>工程变量未变化</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="532"/>
        <source>Cannot open %1: no editor jump target is registered</source>
        <translation>无法打开 %1：没有注册编辑器跳转目标</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="538"/>
        <source>Cannot open %1: this build has no jump seam</source>
        <translation>无法打开 %1：此构建没有跳转接缝</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="622"/>
        <source>Open a folder before importing a filelist</source>
        <translation>请先打开文件夹再导入 filelist</translation>
    </message>
    <message>
        <location filename="../src/app/file_dialog_filters_selftest.cpp" line="346"/>
        <location filename="../src/workspace/project/project_panel.cpp" line="629"/>
        <source>Import Filelist</source>
        <translation>导入 filelist</translation>
    </message>
    <message>
        <location filename="../src/common/file_dialog_filters.h" line="76"/>
        <source>Verilog/SystemVerilog/filelist (%1 *.v *.sv *.svh *.vh)</source>
        <translation>Verilog/SystemVerilog/filelist (%1 *.v *.sv *.svh *.vh)</translation>
    </message>
    <message>
        <location filename="../src/common/file_dialog_filters.h" line="78"/>
        <source>Verilog/SystemVerilog (*.v *.sv *.svh *.vh)</source>
        <translation>Verilog/SystemVerilog (*.v *.sv *.svh *.vh)</translation>
    </message>
    <message>
        <location filename="../src/common/file_dialog_filters.h" line="79"/>
        <location filename="../src/workspace/project/project_panel.cpp" line="666"/>
        <source>Filelists (%1)</source>
        <translation>filelist（%1）</translation>
    </message>
    <message>
        <location filename="../src/common/file_dialog_filters.h" line="80"/>
        <source>All Files (*)</source>
        <translation>所有文件 (*)</translation>
    </message>
    <message>
        <location filename="../src/common/file_dialog_filters.h" line="89"/>
        <source>Verilog filelists (%1)</source>
        <translation>Verilog filelist (%1)</translation>
    </message>
    <message>
        <location filename="../src/common/file_dialog_filters.h" line="96"/>
        <source>All files (*)</source>
        <translation>所有文件 (*)</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="678"/>
        <source>Files (%1)</source>
        <translation>文件（%1）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="1055"/>
        <source>Library files (-v) (%1)</source>
        <translation>库文件 (-v)（%1）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="1068"/>
        <source>Library dirs (-y) (%1)</source>
        <translation>库搜索目录 (-y)（%1）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="687"/>
        <source>Include dirs (-I) (%1)</source>
        <translation>包含目录 (-I)（%1）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="692"/>
        <source>Defines (-D) (%1)</source>
        <translation>宏定义 (-D)（%1）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="697"/>
        <source>Variables (%1)</source>
        <translation>变量（%1）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="705"/>
        <source>Diagnostics (%1)</source>
        <translation>诊断（%1）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_service.cpp" line="124"/>
        <source>the Rust project service is unavailable</source>
        <translation>Rust 项目服务不可用</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_state.cpp" line="157"/>
        <location filename="../src/workspace/project/project_state.cpp" line="190"/>
        <source>no state directory is available</source>
        <translation>没有可用的状态目录</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_state.cpp" line="210"/>
        <source>cannot commit %1: %2</source>
        <translation>无法提交 %1：%2</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/global_search.cpp" line="30"/>
        <source>the Rust search service did not report a reason</source>
        <translation>Rust 搜索服务未报告原因</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/global_search.cpp" line="131"/>
        <source>search root does not exist or is not a directory: %1</source>
        <translation>搜索根目录不存在或不是目录：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/global_search.cpp" line="136"/>
        <source>search root is not readable: %1</source>
        <translation>搜索根目录不可读：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/global_search.cpp" line="147"/>
        <source>cannot create the Rust search service</source>
        <translation>无法创建 Rust 搜索服务</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_jump_target.cpp" line="102"/>
        <source>absolute path opened as given; files outside the workspace are allowed</source>
        <translation>绝对路径按原样打开；工作区之外的文件同样允许</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_jump_target.cpp" line="111"/>
        <source>relative path resolved under the workspace root</source>
        <translation>相对路径已按工作区根目录解析</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_jump_target.cpp" line="114"/>
        <source>relative path, not found under the workspace root</source>
        <translation>相对路径，在工作区根目录下未找到</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_jump_target.cpp" line="118"/>
        <source>relative path and the workspace root is unknown</source>
        <translation>相对路径，且工作区根目录未知</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_jump_target.cpp" line="164"/>
        <source>setCursorPosition(%1:%2) failed</source>
        <translation>setCursorPosition(%1:%2) 失败</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_jump_target.cpp" line="182"/>
        <source>Opened %1 line %2</source>
        <translation>已打开 %1 第 %2 行</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_client.cpp" line="125"/>
        <source>the Rust settings store rejected the path</source>
        <translation>Rust 设置存储拒绝了该路径</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_client.cpp" line="126"/>
        <location filename="../src/workspace/settings/settings_client.cpp" line="166"/>
        <source>this build has no vd-ffi settings ABI</source>
        <translation>此构建没有 vd-ffi 设置 ABI</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_client.cpp" line="165"/>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1004"/>
        <source>the Rust settings store rejected the write</source>
        <translation>Rust 设置存储拒绝了写入</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_client.cpp" line="198"/>
        <source>settings load failed (state %1)</source>
        <translation>设置加载失败（状态 %1）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_client.cpp" line="222"/>
        <source>settings save failed (state %1)</source>
        <translation>设置保存失败（状态 %1）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="732"/>
        <source>Loading settings from %1 …</source>
        <translation>正在从 %1 加载设置…</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="735"/>
        <source>settings could not be loaded</source>
        <translation>无法加载设置</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="738"/>
        <source>Settings unavailable; showing the built-in defaults.</source>
        <translation>设置不可用；显示内置默认值。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="759"/>
        <source>Settings loaded from %1</source>
        <translation>已从 %1 加载设置</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="789"/>
        <source>Theme &apos;%1&apos; is invalid; the default theme is applied instead.</source>
        <translation>主题“%1”无效；已改用默认主题。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="829"/>
        <source>Theme &apos;%1&apos; could not be applied.</source>
        <translation>无法应用主题“%1”。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="836"/>
        <source>Theme &apos;%1&apos; applied and stored by the Rust service.</source>
        <translation>主题“%1”已应用并由 Rust 服务存储。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="885"/>
        <source>Shortcut for &apos;%1&apos; set to %2 and stored by the Rust service.</source>
        <translation>“%1”的快捷键已设为 %2，并由 Rust 服务保存。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="901"/>
        <source>Shortcut for &apos;%1&apos; cleared (default restored).</source>
        <translation>已清除“%1”的快捷键（恢复默认）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="973"/>
        <source>Select a command in the table first.</source>
        <translation>请先在表中选择一个命令。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="988"/>
        <source>Preview — press Apply or OK to store it, Cancel to discard.</source>
        <translation>预览——按“应用”或“确定”保存，按“取消”放弃。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1007"/>
        <source>The settings change was applied but could not be stored; see the diagnostics.</source>
        <translation>设置更改已应用但无法保存；请查看诊断。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1012"/>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1076"/>
        <source>Stored by the Rust service in %1</source>
        <translation>已由 Rust 服务存储到 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1103"/>
        <source>Changes discarded; nothing was stored.</source>
        <translation>更改已丢弃；未存储任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1116"/>
        <source>No configuration problems reported by the Rust store.</source>
        <translation>Rust 存储未报告配置问题。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1691"/>
        <source>No conflicting shortcuts.</source>
        <translation>没有冲突的快捷键。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1695"/>
        <source>Conflicting shortcuts: %1</source>
        <translation>快捷键冲突：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1021"/>
        <source>· %1 changed file(s)</source>
        <translation>· %1 个已更改文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1145"/>
        <source>No tags</source>
        <translation>没有标签</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1149"/>
        <source>Remote branches</source>
        <translation>远程分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1159"/>
        <source>No remote branches</source>
        <translation>没有远程分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1163"/>
        <source>Remotes</source>
        <translation>远程仓库</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1175"/>
        <source>No remotes configured</source>
        <translation>尚未配置远程仓库</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1266"/>
        <location filename="../src/workspace/vcs/vcs_selftest.cpp" line="173"/>
        <location filename="../src/workspace/vcs/vcs_selftest.cpp" line="186"/>
        <location filename="../src/workspace/vcs/vcs_selftest.cpp" line="4826"/>
        <source>not a Git or Subversion working tree</source>
        <translation>不是 Git 或 Subversion 工作树</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1268"/>
        <source>%1

Open a directory that is a Git or Subversion working tree to see its branch, changed files and diffs.</source>
        <translation>%1

打开一个 Git 或 Subversion 工作树目录，即可查看其分支、变更文件与差异。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1304"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1903"/>
        <source>No VCS backend available.</source>
        <translation>没有可用的 VCS 后端。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_selftest.cpp" line="183"/>
        <location filename="../src/workspace/vcs/vcs_source.cpp" line="37"/>
        <source>No repository</source>
        <translation>无仓库</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_selftest.cpp" line="4901"/>
        <source>The push operation needs credentials for %1. They are kept in memory for this operation only and are never written to disk.</source>
        <translation>推送操作需要 %1 的凭据。凭据仅存在于本次操作的内存中，绝不写入磁盘。</translation>
    </message>
    <message>
        <location filename="../src/terminal/terminal_panel.cpp" line="72"/>
        <source>Restart</source>
        <translation>重启</translation>
    </message>
    <message>
        <location filename="../src/terminal/terminal_panel.cpp" line="73"/>
        <source>Close the current shell and open a new session</source>
        <translation>关闭当前 shell 并打开新会话</translation>
    </message>
    <message>
        <location filename="../src/terminal/terminal_panel.cpp" line="74"/>
        <source>Clear</source>
        <translation>清空</translation>
    </message>
    <message>
        <location filename="../src/terminal/terminal_panel.cpp" line="75"/>
        <source>Clear the scrollback of this panel</source>
        <translation>清空此面板的回滚内容</translation>
    </message>
    <message>
        <location filename="../src/terminal/terminal_panel.cpp" line="76"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="504"/>
        <source>Close</source>
        <translation>关闭</translation>
    </message>
    <message>
        <location filename="../src/terminal/terminal_panel.cpp" line="77"/>
        <source>Close the terminal panel</source>
        <translation>关闭终端面板</translation>
    </message>
    <message>
        <location filename="../src/terminal/terminal_panel.cpp" line="190"/>
        <source>Shell %1. Press Enter or Restart to start a new session.</source>
        <translation>Shell %1。按 Enter 或“重启”开始新会话。</translation>
    </message>
    <message>
        <location filename="../src/terminal/terminal_panel.cpp" line="200"/>
        <source>Shell</source>
        <translation>Shell</translation>
    </message>
    <message>
        <location filename="../src/terminal/terminal_panel.cpp" line="200"/>
        <source>Shell: %1</source>
        <translation>Shell：%1</translation>
    </message>
    <message>
        <location filename="../src/terminal/terminal_panel.cpp" line="203"/>
        <source>Not started</source>
        <translation>未启动</translation>
    </message>
    <message>
        <location filename="../src/terminal/terminal_panel.cpp" line="207"/>
        <source>Running · pid %1</source>
        <translation>运行中 · pid %1</translation>
    </message>
    <message>
        <location filename="../src/terminal/terminal_panel.cpp" line="211"/>
        <source>Killed · signal %1 (%2)</source>
        <translation>已终止 · 信号 %1（%2）</translation>
    </message>
    <message>
        <location filename="../src/terminal/terminal_panel.cpp" line="217"/>
        <source>Exited · code %1</source>
        <translation>已退出 · 代码 %1</translation>
    </message>
    <message>
        <location filename="../src/terminal/terminal_panel.cpp" line="220"/>
        <source>Stopped · %1</source>
        <translation>已停止 · %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/breadcrumb/breadcrumb_bar.cpp" line="147"/>
        <source>%1: %2 (line %3)</source>
        <translation>%1：%2（第 %3 行）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="961"/>
        <source>Selected LSP backend and CLI lint engine</source>
        <translation>已选 LSP 后端与 CLI lint 引擎</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="67"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="218"/>
        <source>Rename</source>
        <translation>重命名</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1785"/>
        <source>New name:</source>
        <translation>新名称：</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2578"/>
        <source>LSP backend=%1 · lint=%2 · %3</source>
        <translation>LSP 后端=%1 · lint=%2 · %3</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/lint_progress.cpp" line="36"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="158"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="219"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="272"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="320"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="376"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/lint_progress.cpp" line="38"/>
        <source>Re-run</source>
        <translation>重新运行</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/lint_progress.cpp" line="98"/>
        <source>linting…</source>
        <translation>正在 lint…</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/lint_progress.cpp" line="98"/>
        <source>idle</source>
        <translation>空闲</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/lint_progress.cpp" line="111"/>
        <source>no request to re-run: the last pass had no files</source>
        <translation>无法重新运行：上一轮没有文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/lint_progress.cpp" line="176"/>
        <source>cannot re-run this pass</source>
        <translation>无法重新运行本轮</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_integration.cpp" line="318"/>
        <source>No project open — open a folder to build the module catalog.</source>
        <translation>未打开工程——请打开文件夹以构建模块目录。</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_integration.cpp" line="510"/>
        <source>module catalog: retrying after the project model…</source>
        <translation>模块目录：工程模型就绪后重试…</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_integration.cpp" line="556"/>
        <source>Module Tree</source>
        <translation>模块树</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_integration.cpp" line="561"/>
        <source>Empty state: no module catalog yet. Open a project and press Refresh.</source>
        <translation>空状态：尚无模块目录。请打开工程并按“刷新”。</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_integration.cpp" line="567"/>
        <source>Interface</source>
        <translation>接口</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_integration.cpp" line="573"/>
        <source>Empty state: the focused module&apos;s ports appear here once the module catalog is ready.</source>
        <translation>空状态：模块目录就绪后，焦点模块的端口将显示在此处。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="877"/>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="89"/>
        <source>Location</source>
        <translation>位置</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_variables_dialog.cpp" line="21"/>
        <source>Filelist variables</source>
        <translation>filelist 变量</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_variables_dialog.cpp" line="29"/>
        <source>These variables are substituted into filelist paths and include directories.</source>
        <translation>这些变量会被替换进 filelist 路径和包含目录。</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_variables_dialog.cpp" line="40"/>
        <source>Deleting a variable removes its value; if a filelist still references it, the project reports it as missing and asks for it again.</source>
        <translation>删除变量会同时移除它的值；如果 filelist 仍引用它，工程会把它报为“未解析”，并在下次展开时再次询问。</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_variables_dialog.cpp" line="52"/>
        <source>Add variable</source>
        <translation>添加变量</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_variables_dialog.cpp" line="114"/>
        <source>name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_variables_dialog.cpp" line="294"/>
        <source>Enter a variable name</source>
        <translation>请输入变量名</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_variables_dialog.cpp" line="296"/>
        <source>A name may only contain letters, digits and &apos;_&apos;, and cannot start with a digit</source>
        <translation>变量名只能包含字母、数字和下划线，且不能以数字开头</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_variables_dialog.cpp" line="301"/>
        <source>This name appears more than once</source>
        <translation>该名称出现了多次</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_variables_dialog.cpp" line="174"/>
        <source>Removed %1</source>
        <translation>已删除 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_variables_dialog.cpp" line="171"/>
        <source>Removed %1 — the project still needs it and will ask again</source>
        <translation>已删除 %1 —— 工程仍然需要它，会再次询问</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_variables_dialog.cpp" line="122"/>
        <source>value for %1</source>
        <translation>%1 的值</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="18"/>
        <source>Preferences</source>
        <translation>设置</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_advanced.cpp" line="79"/>
        <source>LSP Completion</source>
        <translation>LSP 补全</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_advanced.cpp" line="81"/>
        <source>Keyword Completion (KTextEditor)</source>
        <translation>关键字补全（KTextEditor）</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_advanced.cpp" line="83"/>
        <source>Signature Help (editor-synthesised)</source>
        <translation>签名帮助（编辑器合成）</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_advanced.cpp" line="85"/>
        <source>Code Actions</source>
        <translation>代码操作</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_advanced.cpp" line="87"/>
        <source>Sticky Scroll</source>
        <translation>粘性滚动</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_advanced.cpp" line="89"/>
        <source>Inlay Hints</source>
        <translation>内嵌提示</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_advanced.cpp" line="91"/>
        <source>Snippets</source>
        <translation>代码片段</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_advanced.cpp" line="93"/>
        <source>Indent Guides</source>
        <translation>缩进参考线</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_advanced.cpp" line="95"/>
        <source>Show Whitespace</source>
        <translation>显示空白字符</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_advanced.cpp" line="97"/>
        <source>Column Ruler</source>
        <translation>列标尺</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_advanced.cpp" line="343"/>
        <source>%1 — available (%2)</source>
        <translation>%1——可用（%2）</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_advanced.cpp" line="353"/>
        <source>Module skeleton</source>
        <translation>模块骨架</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_advanced.cpp" line="354"/>
        <source>always_ff block</source>
        <translation>always_ff 块</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_advanced.cpp" line="355"/>
        <source>case statement</source>
        <translation>case 语句</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_context_menu.cpp"/>
        <source>Request FIM Completion</source>
        <translation>请求 FIM 补全</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/fim_wiring.cpp"/>
        <source>FIM needs an editable document</source>
        <translation>FIM 需要可编辑的文档</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/fim_wiring.cpp"/>
        <source>FIM needs a single caret without a selection</source>
        <translation>FIM 需要单一光标且没有选区</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/fim_wiring.cpp"/>
        <source>FIM suggestion ready. Tab inserts it. Esc dismisses it.</source>
        <translation>FIM 建议已就绪。Tab 插入，Esc 取消。</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/fim_wiring.cpp"/>
        <source>FIM suggestion could not be shown at this caret</source>
        <translation>无法在当前光标位置显示 FIM 建议</translation>
    </message>
    <message>
        <source>FIM endpoint is missing</source>
        <translation>FIM 未配置端点</translation>
    </message>
    <message>
        <source>FIM model is missing</source>
        <translation>FIM 未配置模型</translation>
    </message>
    <message>
        <source>FIM endpoint is invalid</source>
        <translation>FIM 端点无效</translation>
    </message>
    <message>
        <source>FIM response is too large</source>
        <translation>FIM 响应过大</translation>
    </message>
    <message>
        <source>FIM response format is invalid</source>
        <translation>FIM 响应格式错误</translation>
    </message>
    <message>
        <source>FIM connection refused</source>
        <translation>FIM 连接被拒绝</translation>
    </message>
    <message>
        <source>FIM host could not be resolved</source>
        <translation>FIM 域名解析失败</translation>
    </message>
    <message>
        <source>FIM TLS failure</source>
        <translation>FIM TLS 失败</translation>
    </message>
    <message>
        <source>FIM network error</source>
        <translation>FIM 网络错误</translation>
    </message>
    <message>
        <source>FIM transport error</source>
        <translation>FIM 传输失败</translation>
    </message>
    <message>
        <source>FIM request timed out</source>
        <translation>FIM 请求超时</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_outline_model.cpp" line="56"/>
        <source>Symbol</source>
        <translation>符号</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_outline_model.cpp" line="58"/>
        <source>Detail</source>
        <translation>详情</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_outline_model.cpp" line="60"/>
        <source>Line</source>
        <translation>行</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/catalog_client.cpp" line="256"/>
        <source>this build has no Rust service layer (vd-ffi), so the module catalog cannot run</source>
        <translation>此构建不含 Rust 服务层（vd-ffi），因此模块目录无法运行</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/catalog_client.cpp" line="291"/>
        <source>no project root: open a folder or start vedit-app with --project &lt;dir&gt;</source>
        <translation>无工程根目录：请打开文件夹，或以 --project &lt;dir&gt; 启动 vedit-app</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/catalog_client.cpp" line="347"/>
        <source>project expansion was rejected: %1</source>
        <translation>工程展开被拒绝：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/catalog_client.cpp" line="356"/>
        <source>expanding the project file set…</source>
        <translation>正在展开工程文件集…</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/catalog_client.cpp" line="384"/>
        <source>the project has no source files, so there is no module catalog to build</source>
        <translation>此工程没有源文件，因此没有可构建的模块目录</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/catalog_client.cpp" line="427"/>
        <source>module catalog was rejected: %1</source>
        <translation>模块目录被拒绝：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/catalog_client.cpp" line="432"/>
        <source>cataloguing %1 project file(s)…</source>
        <translation>正在编目 %1 个工程文件…</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/catalog_client.cpp" line="459"/>
        <source>the project file set expansion did not answer within 300 s</source>
        <translation>工程文件集展开在 300 秒内未响应</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/catalog_client.cpp" line="472"/>
        <source>project expansion failed: %1</source>
        <translation>工程展开失败：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/catalog_client.cpp" line="493"/>
        <source>module catalog failed: %1</source>
        <translation>模块目录失败：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/catalog_client.cpp" line="529"/>
        <source>unknown error</source>
        <translation>未知错误</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="300"/>
        <source>pending</source>
        <translation>待分析</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="303"/>
        <source>saved file</source>
        <translation>已保存的文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_panel.cpp" line="315"/>
        <source>%1 — %2 diagnostic(s)</source>
        <translation>%1 — %2 条诊断</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_integration.cpp" line="82"/>
        <source>Project</source>
        <translation>工程</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="419"/>
        <source>Project: %1 — %2 %3</source>
        <translation>工程：%1 — %2 %3</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="423"/>
        <source>file</source>
        <translation>个文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="424"/>
        <source>files</source>
        <translation>个文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="449"/>
        <source> · %1 unresolved</source>
        <translation> · %1 个未解析变量</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="242"/>
        <source>Session could not be restored (%1) — starting clean</source>
        <translation>会话无法恢复（%1）— 已从干净状态启动</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1268"/>
        <source>Saved</source>
        <translation>已保存</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1269"/>
        <source>Saved %1</source>
        <translation>已保存 %1</translation>
    </message>
    <message>
        <location filename="../src/app/editor_area.cpp" line="1011"/>
        <source>Save As: the pane has no active document</source>
        <translation>另存为：该面板没有活动文档</translation>
    </message>
    <message>
        <location filename="../src/app/editor_area.cpp" line="1018"/>
        <source>Save As: %1 is not an absolute file path</source>
        <translation>另存为：%1 不是绝对文件路径</translation>
    </message>
    <message>
        <location filename="../src/app/editor_area.cpp" line="1041"/>
        <source>Save As: %1 could not be written</source>
        <translation>另存为：无法写入 %1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1576"/>
        <source>no project</source>
        <translation>无工程</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="806"/>
        <source>No diagnostics in this file</source>
        <translation>此文件没有诊断</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1151"/>
        <source>Backend switch failed: %1</source>
        <translation>后端切换失败：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1245"/>
        <source>%1 (%2) — %3 action(s)</source>
        <translation>%1（%2）— %3 个动作</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1247"/>
        <source>no table</source>
        <translation>无能力表</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1250"/>
        <source>unknown basis</source>
        <translation>未知依据</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1277"/>
        <source>Hover needs a KTextEditor view</source>
        <translation>悬停信息需要 KTextEditor 视图</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1292"/>
        <source>Hover request refused by %1</source>
        <translation>%1 拒绝了悬停请求</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1557"/>
        <source>Hover · %1</source>
        <translation>悬停 · %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1629"/>
        <source>checking whether the engine can fix this…</source>
        <translation>正在检查引擎能否修复…</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1713"/>
        <source>The fix could not be applied: the document refused the edit (is it read-only?)</source>
        <translation>无法应用修复：文档拒绝了此次编辑（是否为只读？）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1726"/>
        <source>Fixed %1 with verible-verilog-lint (one undo reverts it)</source>
        <translation>已用 verible-verilog-lint 修复 %1（一次撤销即可还原）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1749"/>
        <source>Rename is not available: %1</source>
        <translation>无法使用重命名：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1767"/>
        <source>Rename needs the cursor on a symbol (line %1, column %2 has none)</source>
        <translation>重命名需要光标位于符号上（第 %1 行第 %2 列没有符号）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1778"/>
        <source>Rename is not possible here: %1</source>
        <translation>此处无法重命名：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1784"/>
        <source>Rename %1</source>
        <translation>重命名 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1795"/>
        <source>%1 refused the rename request</source>
        <translation>%1 拒绝了重命名请求</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1803"/>
        <source>Rename was refused: %1</source>
        <translation>重命名被拒绝：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1832"/>
        <source>Formatting failed: %1</source>
        <translation>格式化失败：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1848"/>
        <source>Formatted with verible-verilog-format</source>
        <translation>已用 verible-verilog-format 格式化</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1849"/>
        <source>Already formatted (verible-verilog-format)</source>
        <translation>已是格式化状态（verible-verilog-format）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1875"/>
        <location filename="../src/workspace/module_tree/module_tree_integration.cpp" line="388"/>
        <source>%1 file(s) outside the top %2 are not analysed</source>
        <translation>%1 个文件位于顶层 %2 之外，未被分析</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1973"/>
        <source>The project file set is still loading — try again in a moment</source>
        <translation>工程文件集仍在加载——请稍后再试</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1975"/>
        <source>No project file set — open a folder first</source>
        <translation>没有工程文件集 — 请先打开一个文件夹</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2001"/>
        <source>Project lint did not start: %1</source>
        <translation>工程级 lint 未启动：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2022"/>
        <source>Linting project with %1…</source>
        <translation>正在用 %1 做工程级 lint…</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2078"/>
        <source>Project lint failed: %1</source>
        <translation>工程 lint 失败：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2336"/>
        <source>%1 needs a KTextEditor view</source>
        <translation>%1 需要 KTextEditor 视图</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2355"/>
        <source>%1 was refused by %2 — the backend session is not ready yet</source>
        <translation>%1 被 %2 拒绝——后端会话尚未就绪</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2393"/>
        <source>No hover from %1 here</source>
        <translation>%1 在这里没有悬停信息</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2452"/>
        <source>No definition found</source>
        <translation>未找到定义</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2475"/>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2540"/>
        <source>%1 reference(s) from %2</source>
        <translation>来自 %2 的 %1 处引用</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2995"/>
        <source>&amp;Lint Project</source>
        <translation>检查工程(&amp;L)</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2998"/>
        <source>Show Backend &amp;Capabilities</source>
        <translation>显示后端能力(&amp;C)</translation>
    </message>
    <message>
        <source>Show Realtime Slang Filelist…</source>
        <translation>查看实时 Slang 文件清单…</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="3001"/>
        <source>Reload Backend Settings</source>
        <translation>重新加载后端设置</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="3041"/>
        <source>&amp;Diagnostics</source>
        <translation>诊断(&amp;D)</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="3057"/>
        <source>Re&amp;parse Project</source>
        <translation>重新解析工程(&amp;P)</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/filetree_integration.cpp" line="51"/>
        <source>Opened %1</source>
        <translation>已打开 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="760"/>
        <source>Settings loaded from %1 with %2 warning(s); the built-in defaults were kept where the file is invalid.</source>
        <translation>已从 %1 载入设置（%2 个警告）；文件无效处的设置已保留内置默认值。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1117"/>
        <source>%1 configuration problem(s) — the built-in defaults were kept where needed:</source>
        <translation>%1 个配置问题 — 需要时已保留内置默认值：</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="203"/>
        <source>edit %1:%2-%3:%4 is outside the file</source>
        <translation>编辑 %1:%2-%3:%4 超出文件范围</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="227"/>
        <source>edit line %1-%2 is outside %3 (%4 line(s))</source>
        <translation>编辑行 %1-%2 超出 %3（共 %4 行）</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="240"/>
        <source>edit column %1-%2 is outside the line</source>
        <translation>编辑列 %1-%2 超出该行范围</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="254"/>
        <source>cannot change %1: %2</source>
        <translation>无法修改 %1：%2</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="262"/>
        <source>cannot change %1: it looks like a binary file</source>
        <translation>无法修改 %1：它看起来是二进制文件</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="348"/>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2972"/>
        <source>Find &amp;References</source>
        <translation>查找引用(&amp;R)</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="350"/>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2976"/>
        <source>&amp;Rename Symbol...</source>
        <translation>重命名符号(&amp;R)…</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="352"/>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2980"/>
        <source>&amp;Format Document</source>
        <translation>格式化文档(&amp;F)</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="354"/>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2992"/>
        <source>Show &amp;Hover</source>
        <translation>显示悬停(&amp;H)</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="356"/>
        <source>&amp;Next Diagnostic</source>
        <translation>下一个诊断(&amp;N)</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="358"/>
        <source>&amp;Previous Diagnostic</source>
        <translation>上一个诊断(&amp;P)</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="943"/>
        <source>Rename applied: %1 edit(s) in %2 file(s) — %3 document(s) changed in the editor, %4 file(s) written on disk</source>
        <translation>重命名已应用：%2 个文件共 %1 处编辑 — 编辑器中修改 %3 个文档，磁盘上写入 %4 个文件</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="957"/>
        <source>the rename answer contained no edits</source>
        <translation>重命名结果不含任何编辑</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="968"/>
        <source>an edit has no target file</source>
        <translation>有一处编辑没有目标文件</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="1014"/>
        <source>KTextEditor refused to replace %1:%2</source>
        <translation>KTextEditor 拒绝替换 %1:%2</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2428"/>
        <source>Rename failed: %1</source>
        <translation>重命名失败：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2445"/>
        <source>Rename needs the KTextEditor editor</source>
        <translation>重命名需要 KTextEditor 编辑器</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="865"/>
        <source>References</source>
        <translation>引用</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="878"/>
        <source>Snippet</source>
        <translation>片段</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="895"/>
        <source>the symbol under the cursor</source>
        <translation>光标处的符号</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="897"/>
        <source>%1 reference(s) for %2</source>
        <translation>%2 有 %1 处引用</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="900"/>
        <source>No references found for %1 — the backend returned no location.</source>
        <translation>没有找到 %1 的引用 — 后端未返回任何位置。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1019"/>
        <source>Automatic project lint did not start: %1</source>
        <translation>自动工程 lint 未启动：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2535"/>
        <source>No references found for %1</source>
        <translation>没有找到 %1 的引用</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2536"/>
        <source>this symbol</source>
        <translation>该符号</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="84"/>
        <source>the name is empty</source>
        <translation>名称为空</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="87"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="120"/>
        <source>it starts with &apos;-&apos;</source>
        <translation>以 &apos;-&apos; 开头</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="91"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="124"/>
        <source>it contains a space or a control character</source>
        <translation>包含空格或控制字符</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="95"/>
        <source>it contains &apos;..&apos;</source>
        <translation>包含 &apos;..&apos;</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="98"/>
        <source>it starts or ends with &apos;/&apos;</source>
        <translation>以 &apos;/&apos; 开头或结尾</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="101"/>
        <source>it ends with &apos;.&apos; or &apos;.lock&apos;</source>
        <translation>以 &apos;.&apos; 或 &apos;.lock&apos; 结尾</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="105"/>
        <source>it contains a character git refuses in a ref</source>
        <translation>包含 git 不允许出现在引用中的字符</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="117"/>
        <source>the URL is empty</source>
        <translation>URL 为空</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="38"/>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="185"/>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="215"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="138"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="157"/>
        <source>Commit</source>
        <translation>提交</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="157"/>
        <source>Commit includes all staged changes in this repository, including any files outside the open folder.</source>
        <translation>提交会包含此仓库中所有已暂存的变更，包括打开文件夹之外的文件。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="48"/>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="185"/>
        <source>Date</source>
        <translation>日期</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="51"/>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="185"/>
        <source>Subject</source>
        <translation>主题</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="65"/>
        <source>binary</source>
        <translation>二进制</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="95"/>
        <source>Open a working tree to browse its history.</source>
        <translation>打开一个工作树以浏览其历史。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="142"/>
        <source>Search commit messages</source>
        <translation>搜索提交信息</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="145"/>
        <source>Search the commit messages (literal, case-insensitive)</source>
        <translation>搜索提交信息（字面匹配，不区分大小写）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="155"/>
        <source>Previous</source>
        <translation>上一页</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="157"/>
        <source>Next</source>
        <translation>下一页</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="167"/>
        <source>File path (repository-relative)</source>
        <translation>文件路径（相对于仓库）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="168"/>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="216"/>
        <source>File history</source>
        <translation>文件历史</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="170"/>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="217"/>
        <source>Blame</source>
        <translation>追溯</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="172"/>
        <source>Compare selected</source>
        <translation>比较所选</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="218"/>
        <source>Compare</source>
        <translation>比较</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="439"/>
        <source>Select two commits to compare.</source>
        <translation>请选择两个提交进行比较。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="471"/>
        <source>The history read failed.</source>
        <translation>历史读取失败。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="471"/>
        <source>The history read failed: %1</source>
        <translation>历史读取失败：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="474"/>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="483"/>
        <source>Git history</source>
        <translation>Git 历史</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="484"/>
        <source>Git history · %1 commit(s) on this page</source>
        <translation>Git 历史 · 本页 %1 个提交</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="499"/>
        <source>Commits %1–%2</source>
        <translation>提交 %1–%2</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="504"/>
        <source>No more commits.</source>
        <translation>没有更多提交。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="506"/>
        <source>No commits to show: %1</source>
        <translation>没有可显示的提交：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="508"/>
        <source>No commit matches &quot;%1&quot;.</source>
        <translation>没有提交匹配“%1”。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="510"/>
        <source>This repository has no commits yet.</source>
        <translation>此仓库还没有任何提交。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="520"/>
        <source>The commit could not be read.</source>
        <translation>无法读取该提交。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="521"/>
        <source>The commit could not be read: %1</source>
        <translation>无法读取该提交：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="541"/>
        <source>The file history could not be read.</source>
        <translation>无法读取文件历史。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="542"/>
        <source>The file history could not be read: %1</source>
        <translation>无法读取文件历史：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="547"/>
        <source>History of %1</source>
        <translation>%1 的历史</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="549"/>
        <source>No commit touches this path.</source>
        <translation>没有提交涉及此路径。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="560"/>
        <source>Blame could not be read.</source>
        <translation>无法读取追溯信息。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="561"/>
        <source>Blame could not be read: %1</source>
        <translation>无法读取追溯信息：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="567"/>
        <source>Blame of %1</source>
        <translation>%1 的追溯</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="586"/>
        <source>The comparison could not be read.</source>
        <translation>无法读取比较结果。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="587"/>
        <source>The comparison could not be read: %1</source>
        <translation>无法读取比较结果：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="59"/>
        <source>Double-click a port: jump to its declaration. Ctrl+double-click: jump to this module&apos;s instantiation statement. The module catalog has no per-connection position, so Ctrl+double-click targets the instance statement, not the connected port.</source>
        <translation>双击端口：跳转到其声明。Ctrl+双击：跳转到本模块的例化语句。模块目录没有逐连接的位置信息，因此 Ctrl+双击定位到例化语句，而不是被连接的端口。</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="85"/>
        <source>Name</source>
        <translation>名称</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="86"/>
        <source>Direction</source>
        <translation>方向</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="87"/>
        <source>Type</source>
        <translation>类型</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="88"/>
        <source>Width</source>
        <translation>位宽</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="115"/>
        <source>Double-click a port for its declaration; Ctrl+double-click for the instantiation statement.</source>
        <translation>双击端口查看其声明；Ctrl+双击查看例化语句。</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="118"/>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="163"/>
        <location filename="../src/workspace/module_tree/module_tree_integration.cpp" line="301"/>
        <location filename="../src/workspace/module_tree/module_tree_integration.cpp" line="399"/>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="162"/>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="174"/>
        <source>No module catalog yet: open a project and press Refresh.</source>
        <translation>尚无模块目录：请打开工程并按“刷新”。</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="170"/>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="184"/>
        <source>No modules found: slang reported no module definitions for this project.</source>
        <translation>未找到模块：slang 未报告此工程的任何模块定义。</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="182"/>
        <source>No focused module — select a module in the Module Tree, or put the caret inside a module definition.</source>
        <translation>没有焦点模块——请在模块树中选择一个模块，或将光标置于模块定义内。</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="191"/>
        <source>Module %1 · %2 port(s)</source>
        <translation>模块 %1 · %2 个端口</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="236"/>
        <source>Packed width derived from `%1`</source>
        <translation>位宽由 `%1` 推导</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="248"/>
        <source>%1 · double-click: jump to the port declaration; Ctrl+double-click: jump to this module&apos;s instantiation statement</source>
        <translation>%1 · 双击：跳转到端口声明；Ctrl+双击：跳转到本模块的例化语句</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="277"/>
        <source>port %1 has no declaration position in the catalog, so nothing was opened</source>
        <translation>端口 %1 在模块目录中没有声明位置，因此未打开任何内容</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="283"/>
        <source>port %1 declaration</source>
        <translation>端口 %1 的声明</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="293"/>
        <source>no instantiation of %1 was catalogued: it is a design top, so there is no instance statement to jump to</source>
        <translation>未编目到 %1 的任何例化：它是设计顶层，因此没有可跳转的实例语句</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="310"/>
        <source>%1 · %2 · %3</source>
        <translation>%1 · %2 · %3</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="319"/>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="326"/>
        <source>instantiation chooser cancelled</source>
        <translation>已取消例化选择</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="334"/>
        <source>the instantiation in %1 has no source position in the catalog</source>
        <translation>%1 中的例化在模块目录中没有源位置</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="339"/>
        <source>instantiation of %1 in %2</source>
        <translation>%1 在 %2 中的例化</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="372"/>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="382"/>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="592"/>
        <source>%1 → %2</source>
        <translation>%1 → %2</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="375"/>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="387"/>
        <source>%1: no jump target is registered (the editor lane is not installed), so nothing was opened</source>
        <translation>%1：未注册跳转目标（未安装编辑器 lane），因此未打开任何内容</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="386"/>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="398"/>
        <source>%1: the editor rejected the jump to %2 — %3</source>
        <translation>%1：编辑器拒绝了跳转到 %2 的请求 —— %3</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="394"/>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="406"/>
        <source>%1: the jump request (%2) was refused — %3</source>
        <translation>%1：跳转请求（%2）被拒绝 —— %3</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="390"/>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="397"/>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="402"/>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="410"/>
        <source>no reason was reported</source>
        <translation>未报告原因</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="351"/>
        <source>%1: the catalog reports no usable position (file=%2, line=%3, column=%4), so nothing was opened</source>
        <translation>%1：模块目录没有可用位置（文件=%2，行=%3，列=%4），因此未打开任何内容</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/interface_panel.cpp" line="357"/>
        <source>&lt;none&gt;</source>
        <translation>&lt;无&gt;</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="144"/>
        <source>Commit message</source>
        <translation>提交说明</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="148"/>
        <source>Author (optional, e.g. Name &lt;mail@example.com&gt;)</source>
        <translation>作者（可选，例如 姓名 &lt;mail@example.com&gt;）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="149"/>
        <source>Amend the previous commit</source>
        <translation>修补上一次提交</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="151"/>
        <source>Message</source>
        <translation>说明</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="41"/>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="185"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="152"/>
        <source>Author</source>
        <translation>作者</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="195"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3092"/>
        <source>New branch</source>
        <translation>新建分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="196"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3102"/>
        <source>Rename branch</source>
        <translation>重命名分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="201"/>
        <source>Branch name</source>
        <translation>分支名称</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="202"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="459"/>
        <source>Branch</source>
        <translation>分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="206"/>
        <source>Start point (optional, defaults to HEAD)</source>
        <translation>起点（可选，默认 HEAD）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="207"/>
        <source>Start point</source>
        <translation>起点</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="211"/>
        <source>Switch to the new branch</source>
        <translation>切换到新分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="217"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="271"/>
        <source>Create</source>
        <translation>创建</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="258"/>
        <source>New tag</source>
        <translation>新建标签</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="263"/>
        <source>Tag name</source>
        <translation>标签名称</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="266"/>
        <source>Target commit (optional, defaults to HEAD)</source>
        <translation>目标提交（可选，默认 HEAD）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="267"/>
        <source>Tag</source>
        <translation>标签</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="268"/>
        <source>Target</source>
        <translation>目标</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="303"/>
        <source>Add remote</source>
        <translation>添加远程仓库</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="304"/>
        <source>Change remote URL</source>
        <translation>修改远程仓库 URL</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="314"/>
        <source>Remote</source>
        <translation>远程仓库</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="315"/>
        <source>URL</source>
        <translation>URL</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="318"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1393"/>
        <source>Add</source>
        <translation>添加</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="319"/>
        <source>Save</source>
        <translation>保存</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="349"/>
        <source>Credentials required</source>
        <translation>需要凭据</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="358"/>
        <source>User name</source>
        <translation>用户名</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="362"/>
        <source>Password or token</source>
        <translation>密码或令牌</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="363"/>
        <source>User</source>
        <translation>用户</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="364"/>
        <source>Password</source>
        <translation>密码</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="367"/>
        <source>The credentials are kept in memory for this operation only. They are not written to disk, not stored in the repository configuration and not written to any log.</source>
        <translation>凭据仅存在于本次操作的内存中：不写入磁盘，不写入仓库配置，也不写入任何日志。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="375"/>
        <source>Retry</source>
        <translation>重试</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_history.cpp" line="114"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="665"/>
        <source>Loading…</source>
        <translation>加载中…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="63"/>
        <source>Merge</source>
        <translation>合并</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="65"/>
        <source>Rebase</source>
        <translation>变基</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="67"/>
        <source>Cherry-pick</source>
        <translation>拣选</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="69"/>
        <source>Revert</source>
        <translation>回退</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="405"/>
        <source>Git workspace</source>
        <translation>Git 工作区</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="408"/>
        <source>Stashes</source>
        <translation>暂存（stash）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="419"/>
        <source>Message (optional)</source>
        <translation>说明（可选）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="420"/>
        <source>Stash message</source>
        <translation>暂存说明</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="431"/>
        <source>Save stash</source>
        <translation>保存暂存</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="433"/>
        <source>Pop</source>
        <translation>弹出（pop）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="435"/>
        <source>Apply</source>
        <translation>应用（apply）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="437"/>
        <source>Drop</source>
        <translation>删除（drop）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="442"/>
        <source>Worktrees</source>
        <translation>工作树（worktree）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="453"/>
        <source>Path (absolute, or beside the repository)</source>
        <translation>路径（绝对路径，或仓库旁）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="457"/>
        <source>Existing branch (optional, defaults to the current commit)</source>
        <translation>现有分支（可选，默认使用当前提交）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="458"/>
        <source>Worktree path</source>
        <translation>工作树路径</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="462"/>
        <source>Add worktree</source>
        <translation>添加工作树</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="466"/>
        <source>Remove worktree</source>
        <translation>移除工作树</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="475"/>
        <source>Submodules</source>
        <translation>子模块</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="479"/>
        <source>Initialize submodules</source>
        <translation>初始化子模块</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="485"/>
        <source>Update submodules</source>
        <translation>更新子模块</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="575"/>
        <location filename="../src/workspace/vcs/vcs_selftest.cpp" line="1556"/>
        <source>detached</source>
        <translation>分离 HEAD</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="578"/>
        <source>main</source>
        <translation>主工作树</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="704"/>
        <source>Branches and tags</source>
        <translation>分支与标签</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="718"/>
        <source>Changes</source>
        <translation>变更</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="723"/>
        <source>Staged</source>
        <translation>已暂存</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="737"/>
        <source>Diff</source>
        <translation>差异</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="769"/>
        <source>Re-read the working tree now</source>
        <translation>立即重新读取工作树</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="770"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1394"/>
        <source>Stage</source>
        <translation>暂存</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="772"/>
        <source>Stage the selected file</source>
        <translation>暂存所选文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="773"/>
        <source>Unstage</source>
        <translation>取消暂存</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="775"/>
        <source>Unstage the selected file</source>
        <translation>取消暂存所选文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="776"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1396"/>
        <source>Discard…</source>
        <translation>丢弃…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="778"/>
        <source>Throw the selected file&apos;s working-tree changes away</source>
        <translation>丢弃所选文件的工作树改动</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="779"/>
        <source>Commit…</source>
        <translation>提交…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="781"/>
        <source>Commit the staged changes</source>
        <translation>提交已暂存的改动</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="784"/>
        <source>Remove…</source>
        <translation>移除…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="786"/>
        <source>Remove the selected file from the working copy</source>
        <translation>从工作副本中移除所选文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="800"/>
        <source>Fetch</source>
        <translation>获取</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="802"/>
        <source>Fetch from the configured remote</source>
        <translation>从已配置的远程仓库获取</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="803"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1398"/>
        <source>Pull</source>
        <translation>拉取</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="805"/>
        <source>Fast-forward the current branch from its upstream</source>
        <translation>从上游快进当前分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="806"/>
        <source>Push</source>
        <translation>推送</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="808"/>
        <source>Push the current branch (tracks it on the first push)</source>
        <translation>推送当前分支（首次推送时建立跟踪）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="809"/>
        <source>Branch…</source>
        <translation>分支…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="811"/>
        <source>Create a branch</source>
        <translation>创建分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="812"/>
        <source>Tag…</source>
        <translation>标签…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="814"/>
        <source>Create a tag</source>
        <translation>创建标签</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="815"/>
        <source>Remote…</source>
        <translation>远程仓库…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="817"/>
        <source>Add a remote</source>
        <translation>添加远程仓库</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="819"/>
        <source>Workspace…</source>
        <translation>工作区…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="821"/>
        <source>Stashes, linked worktrees and submodules</source>
        <translation>暂存、关联工作树与子模块</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="828"/>
        <source>Continue</source>
        <translation>继续</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="831"/>
        <source>Continue the operation in progress once the resolution is staged</source>
        <translation>解决冲突暂存后继续当前操作</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="832"/>
        <source>Abort</source>
        <translation>中止</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="834"/>
        <source>Abort the operation in progress and restore the branch</source>
        <translation>中止当前操作并恢复分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1113"/>
        <source>Branches</source>
        <translation>分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1121"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1131"/>
        <source>* %1</source>
        <translation>* %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1130"/>
        <source>no branch reported</source>
        <translation>未报告分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1135"/>
        <source>Tags</source>
        <translation>标签</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1395"/>
        <source>Revert…</source>
        <translation>还原…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1397"/>
        <source>Update</source>
        <translation>更新</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1755"/>
        <source>%1 in progress. %2 conflicted file(s) in this folder. Resolve and stage all repository conflicts, including files outside this folder, before continuing.</source>
        <translation>%1 进行中。此文件夹内有 %2 个冲突文件。继续前，请解决仓库中所有冲突并暂存结果，包括此文件夹之外的文件。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1539"/>
        <source>A rebase target is required; nothing was written.</source>
        <translation>需要 rebase 目标；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1547"/>
        <source>the current branch</source>
        <translation>当前分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1549"/>
        <source>Rebase %1 onto %2?

Rebase rewrites the commits of %1: every commit after %2 is replayed on top of it and gets a new id. A published branch must be force-pushed afterwards. Conflicts stop the rebase until you Continue or Abort.</source>
        <translation>将 %1 rebase 到 %2？

rebase 会重写 %1 的提交：%2 之后的每个提交都会在其之上重放并获得新的 id。已发布的分支之后必须强制推送（force-push）。冲突会中止 rebase，直到你选择 Continue 或 Abort。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1556"/>
        <source>Rebase the branch?</source>
        <translation>Rebase 分支？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1558"/>
        <source>Rebase cancelled; nothing was written.</source>
        <translation>已取消 rebase；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1601"/>
        <source>The reset mode must be soft, mixed or hard; nothing was written.</source>
        <translation>重置模式必须是 soft、mixed 或 hard；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1607"/>
        <source>Reset %1 to %2 (%3)?

Commits after %2 are removed from the branch; %3 decides whether the index and the working tree follow.</source>
        <translation>将 %1 重置到 %2（%3）？

%2 之后的提交将从分支移除；%3 决定索引与工作树是否随之更新。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1613"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1623"/>
        <source>Reset the branch?</source>
        <translation>重置分支？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1614"/>
        <source>Discard the working tree as well?</source>
        <translation>同时丢弃工作树？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1615"/>
        <source>A hard reset also throws away every uncommitted change in the working tree. This cannot be undone from the panel. Continue?</source>
        <translation>硬重置还会丢弃工作树中所有未提交的更改。此操作无法从面板撤销。继续？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1619"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1624"/>
        <source>Reset cancelled; nothing was written.</source>
        <translation>已取消重置；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1642"/>
        <source>Delete untracked files?</source>
        <translation>删除未跟踪文件？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1643"/>
        <source>Delete %1 untracked file(s)?

%2</source>
        <translation>删除 %1 个未跟踪文件？

%2</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1646"/>
        <source>Delete them permanently?</source>
        <translation>永久删除这些文件？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1647"/>
        <source>The files are not in the repository; deleting them cannot be undone from the panel. Continue?</source>
        <translation>这些文件不在仓库中；删除后无法从面板恢复。继续？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1649"/>
        <source>Clean cancelled; nothing was written.</source>
        <translation>已取消清理；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1761"/>
        <source>Revert changes?</source>
        <translation>还原更改？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1762"/>
        <source>Revert the working-copy changes of %1?

This cannot be undone.</source>
        <translation>还原 %1 的工作副本更改？

此操作无法撤销。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1765"/>
        <source>Revert the changes permanently?</source>
        <translation>永久还原更改？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1766"/>
        <source>The working-copy changes of %1 are lost and cannot be restored from the panel. Continue?</source>
        <translation>%1 的工作副本更改将丢失，无法从面板恢复。继续？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1769"/>
        <source>Revert cancelled; nothing was written.</source>
        <translation>已取消还原；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1791"/>
        <source>Discard the changes permanently?</source>
        <translation>永久丢弃这些更改？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1792"/>
        <source>The working-tree changes of %1 are lost and cannot be restored from the panel. Continue?</source>
        <translation>%1 的工作树更改将丢失且无法从面板恢复。继续？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1818"/>
        <source>Subversion has no amend: commit a new revision instead; nothing was written.</source>
        <translation>Subversion 不支持 amend：请改为提交新修订；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1873"/>
        <source>Remove the file?</source>
        <translation>移除文件？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1874"/>
        <source>Remove %1 from the working copy?

The file is scheduled for deletion and deleted by the next commit; revert restores it.</source>
        <translation>从工作副本中移除 %1？

该文件会被安排删除，并在下次提交时真正删除；revert 可以恢复它。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1878"/>
        <source>Remove the file permanently?</source>
        <translation>永久移除文件？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1879"/>
        <source>The working copy deletes %1 now. The removal is only recorded in the repository by the next commit. Continue?</source>
        <translation>工作副本会立即删除 %1，但删除只有在下次提交后才记录到仓库。继续？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1884"/>
        <source>Removal cancelled; nothing was written.</source>
        <translation>已取消移除；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2072"/>
        <source>Merged %1.</source>
        <translation>已合并 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2076"/>
        <source>Rebased onto %1.</source>
        <translation>已变基到 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2080"/>
        <source>Cherry-picked %1.</source>
        <translation>已拣选 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2084"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2141"/>
        <source>Reverted %1.</source>
        <translation>已回退 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2088"/>
        <source>Reset to %1.</source>
        <translation>已重置到 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2092"/>
        <source>Deleted %1 untracked file(s).</source>
        <translation>已删除 %1 个未跟踪文件。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2096"/>
        <source>Continued the %1.</source>
        <translation>已继续 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2100"/>
        <source>Aborted the %1.</source>
        <translation>已中止 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2109"/>
        <source>The working tree was stashed.</source>
        <translation>工作区已暂存。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2112"/>
        <source>The stash was applied and dropped.</source>
        <translation>暂存已应用并弹出。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2115"/>
        <source>The stash was applied.</source>
        <translation>暂存已应用。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2118"/>
        <source>The stash was dropped.</source>
        <translation>暂存已删除。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2121"/>
        <source>Worktree added at %1.</source>
        <translation>已在 %1 添加工作树。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2125"/>
        <source>Worktree %1 removed.</source>
        <translation>已移除工作树 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2129"/>
        <source>Submodules initialized.</source>
        <translation>子模块已初始化。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2132"/>
        <source>Submodules updated.</source>
        <translation>子模块已更新。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2140"/>
        <source>Added %1.</source>
        <translation>已添加 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2142"/>
        <source>Removed %1.</source>
        <translation>已移除 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2147"/>
        <source>Committed the working copy.</source>
        <translation>已提交工作副本。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2150"/>
        <source>Working copy updated.</source>
        <translation>工作副本已更新。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2270"/>
        <source>The %1 operation needs credentials for the remote. They are kept in memory for this operation only and are never written to disk.</source>
        <translation>%1 操作需要远程仓库的凭据。凭据仅存在于本次操作的内存中，绝不写入磁盘。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2275"/>
        <source>The %1 operation needs credentials for %2. They are kept in memory for this operation only and are never written to disk.</source>
        <translation>%1 操作需要 %2 的凭据。凭据仅存在于本次操作的内存中，绝不写入磁盘。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2294"/>
        <source>Authentication is required but no credential dialog is available headless; nothing was written.</source>
        <translation>需要认证，但此版本没有可用的凭据对话框；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2373"/>
        <source>No remote is configured; add a remote first.</source>
        <translation>尚未配置远程仓库；请先添加远程仓库。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2401"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2442"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2460"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2491"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2670"/>
        <source>Invalid branch name: %1; nothing was written.</source>
        <translation>分支名称无效：%1；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2408"/>
        <source>Invalid start point: %1; nothing was written.</source>
        <translation>起点无效：%1；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2470"/>
        <source>Delete the branch permanently?</source>
        <translation>永久删除分支？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2471"/>
        <source>The branch %1 is removed; this cannot be undone from the panel. Continue?</source>
        <translation>分支 %1 将被删除；此操作无法从面板撤销。继续？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2497"/>
        <source>Invalid new branch name: %1; nothing was written.</source>
        <translation>新分支名称无效：%1；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2516"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2542"/>
        <source>Invalid tag name: %1; nothing was written.</source>
        <translation>标签名称无效：%1；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2523"/>
        <source>Invalid target: %1; nothing was written.</source>
        <translation>目标无效：%1；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2550"/>
        <source>Delete the tag permanently?</source>
        <translation>永久删除标签？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2551"/>
        <source>The tag %1 is removed; this cannot be undone from the panel. Continue?</source>
        <translation>标签 %1 将被删除；此操作无法从面板撤销。继续？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2571"/>
        <source>Invalid ref: %1; nothing was written.</source>
        <translation>引用无效：%1；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2589"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2614"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2645"/>
        <source>Invalid remote name: %1; nothing was written.</source>
        <translation>远程仓库名称无效：%1；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2595"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2651"/>
        <source>Invalid URL: %1; nothing was written.</source>
        <translation>URL 无效：%1；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2624"/>
        <source>Remove the remote permanently?</source>
        <translation>永久移除远程仓库？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2625"/>
        <source>The remote %1 and its remote-tracking branches are removed. Continue?</source>
        <translation>远程仓库 %1 及其远程跟踪分支将被移除。继续？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2707"/>
        <source>This VCS source has no workspace listing.</source>
        <translation>此 VCS 源没有工作区列表读取路径。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2711"/>
        <source>Stashes and worktrees are Git concepts; this working tree uses another backend.</source>
        <translation>暂存与工作树是 Git 的概念；此工作区使用的是另一种后端。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2744"/>
        <source>Stashes: %1, worktrees: %2</source>
        <translation>暂存：%1，工作树：%2</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2768"/>
        <source>%1 stash(es), %2 worktree(s)</source>
        <translation>%1 个暂存，%2 个工作树</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2848"/>
        <source>the newest stash</source>
        <translation>最新的暂存</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2851"/>
        <source>Drop the stash?</source>
        <translation>删除暂存？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2852"/>
        <source>Drop %1?

The stash entry is deleted; its changes are lost unless another reference holds the commit.</source>
        <translation>删除 %1？

暂存条目将被删除；除非另有引用持有该提交，否则其改动会丢失。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2856"/>
        <source>Drop the stash permanently?</source>
        <translation>永久删除暂存？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2857"/>
        <source>The stash entry cannot be restored from the panel after it is dropped. Continue?</source>
        <translation>暂存条目删除后无法从面板恢复。继续？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2861"/>
        <source>Stash drop cancelled; nothing was written.</source>
        <translation>已取消删除暂存；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2879"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2905"/>
        <source>A worktree path is required; nothing was written.</source>
        <translation>需要工作树路径；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2885"/>
        <source>The worktree path cannot start with &apos;-&apos;; nothing was written.</source>
        <translation>工作树路径不能以 &apos;-&apos; 开头；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2911"/>
        <source>Remove the worktree?</source>
        <translation>移除工作树？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2912"/>
        <source>Remove the worktree at %1?

The checkout is deleted. The branch and its commits stay in the repository.</source>
        <translation>移除 %1 处的工作树？

检出的目录将被删除；分支及其提交仍保留在仓库中。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2916"/>
        <source>Remove the worktree permanently?</source>
        <translation>永久移除工作树？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2917"/>
        <source>The worktree directory is deleted. Git refuses a worktree with modified or untracked files, so run it again after cleaning it up. Continue?</source>
        <translation>工作树目录将被删除。Git 会拒绝带有已修改或未跟踪文件的工作树，请清理后重试。继续？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2920"/>
        <source>Worktree removal cancelled; nothing was written.</source>
        <translation>已取消移除工作树；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3079"/>
        <source>Merge into the current branch</source>
        <translation>合并到当前分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3081"/>
        <source>Rebase the current branch onto this</source>
        <translation>将当前分支变基到此</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3083"/>
        <source>Reset the current branch here (soft)</source>
        <translation>将当前分支重置到此（soft）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3085"/>
        <source>Reset the current branch here (mixed)</source>
        <translation>将当前分支重置到此（mixed）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3087"/>
        <source>Reset the current branch here (hard)</source>
        <translation>将当前分支重置到此（hard）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3126"/>
        <source>Change URL…</source>
        <translation>修改 URL…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3128"/>
        <source>Remove remote…</source>
        <translation>移除远程仓库…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2465"/>
        <source>Delete the branch?</source>
        <translation>删除分支？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2466"/>
        <source>Delete branch %1?

The commits it points at become unreachable from the branch list. This cannot be undone from the panel.</source>
        <translation>删除分支 %1？

该分支指向的提交将无法再从分支列表访问。此操作无法从面板撤销。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2474"/>
        <source>Branch deletion cancelled; nothing was written.</source>
        <translation>已取消删除分支；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2547"/>
        <source>Delete the tag?</source>
        <translation>删除标签？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2548"/>
        <source>Delete tag %1?

This cannot be undone from the panel.</source>
        <translation>删除标签 %1？

此操作无法从面板撤销。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2554"/>
        <source>Tag deletion cancelled; nothing was written.</source>
        <translation>已取消删除标签；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2619"/>
        <source>Remove the remote?</source>
        <translation>移除远程仓库？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2620"/>
        <source>Remove the remote %1?

The remote-tracking branches it owns are removed with it; the commits stay in the repository.</source>
        <translation>移除远程仓库 %1？

它拥有的远程跟踪分支会一并移除；提交仍保留在仓库中。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2628"/>
        <source>Remote removal cancelled; nothing was written.</source>
        <translation>已取消移除远程仓库；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2676"/>
        <source>Invalid upstream: %1; nothing was written.</source>
        <translation>上游无效：%1；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3010"/>
        <source>Branch creation cancelled; nothing was written.</source>
        <translation>已取消创建分支；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3028"/>
        <source>Tag creation cancelled; nothing was written.</source>
        <translation>已取消创建标签；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3040"/>
        <source>Remote creation cancelled; nothing was written.</source>
        <translation>已取消添加远程仓库；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3057"/>
        <source>Remote change cancelled; nothing was written.</source>
        <translation>已取消修改远程仓库；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3077"/>
        <source>Switch to this branch</source>
        <translation>切换到此分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3089"/>
        <source>Create a branch here…</source>
        <translation>在此处创建分支…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3093"/>
        <source>Branch name (from %1)</source>
        <translation>分支名称（基于 %1）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3099"/>
        <source>Rename…</source>
        <translation>重命名…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3103"/>
        <source>New name for %1</source>
        <translation>%1 的新名称</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3109"/>
        <source>Delete branch…</source>
        <translation>删除分支…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3111"/>
        <source>Set as upstream</source>
        <translation>设为上游</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3114"/>
        <source>Check out this tag</source>
        <translation>检出此标签</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3116"/>
        <source>Delete tag…</source>
        <translation>删除标签…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3119"/>
        <source>Track this branch</source>
        <translation>跟踪此分支</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="3121"/>
        <source>Check out (detached HEAD)</source>
        <translation>检出（分离 HEAD）</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1293"/>
        <source>the VCS backend reported a failure</source>
        <translation>VCS 后端报告了失败</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1295"/>
        <source>The VCS backend failed: %1</source>
        <translation>VCS 后端失败：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1500"/>
        <source>Confirmation is unavailable headless; nothing was written.</source>
        <translation>无界面环境无法确认，未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1710"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1756"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1784"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1868"/>
        <source>Select a changed file first.</source>
        <translation>请先选择一个变更文件。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1735"/>
        <source>Select a staged file first.</source>
        <translation>请先选择一个已暂存文件。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1788"/>
        <source>Discard changes?</source>
        <translation>丢弃改动？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1789"/>
        <source>Discard the working-tree changes of %1?

This cannot be undone.</source>
        <translation>丢弃 %1 的工作树改动？

此操作无法撤销。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1795"/>
        <source>Discard cancelled; nothing was written.</source>
        <translation>已取消丢弃，未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1813"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1835"/>
        <source>A commit message is required.</source>
        <translation>必须填写提交说明。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1839"/>
        <source>Amend the last commit?</source>
        <translation>修补上一次提交？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2120"/>
        <source>Amending rewrites the previous commit using all staged changes in this repository, including any files outside the open folder. Continue?</source>
        <translation>修补会用此仓库中所有已暂存的变更重写上一次提交，包括打开文件夹之外的文件。是否继续？</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1842"/>
        <source>Amend cancelled; nothing was written.</source>
        <translation>已取消修补，未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1908"/>
        <source>This build has no VCS write support.</source>
        <translation>此构建不支持 VCS 写操作。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1924"/>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2179"/>
        <source>Working…</source>
        <translation>处理中…</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1976"/>
        <source>Authentication cancelled; the operation was aborted and nothing was written.</source>
        <translation>已取消认证；操作已中止，未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="1981"/>
        <source>Authentication needs both a user name and a password; nothing was written.</source>
        <translation>认证需要用户名和密码；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2007"/>
        <source>Staged %1</source>
        <translation>已暂存 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2011"/>
        <source>Unstaged %1</source>
        <translation>已取消暂存 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2015"/>
        <source>Discarded the working-tree changes of %1</source>
        <translation>已丢弃 %1 的工作树改动</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2019"/>
        <source>Commit written.</source>
        <translation>提交已写入。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2022"/>
        <source>Fetched from the remote.</source>
        <translation>已从远程仓库获取。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2025"/>
        <source>Pulled the current branch.</source>
        <translation>已拉取当前分支。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2028"/>
        <source>Pushed the current branch.</source>
        <translation>已推送当前分支。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2031"/>
        <source>Branch %1 created.</source>
        <translation>已创建分支 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2035"/>
        <source>Switched to %1.</source>
        <translation>已切换到 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2039"/>
        <source>Branch %1 deleted.</source>
        <translation>已删除分支 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2043"/>
        <source>Branch %1 renamed to %2.</source>
        <translation>已将分支 %1 重命名为 %2。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2048"/>
        <source>Tag %1 created.</source>
        <translation>已创建标签 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2052"/>
        <source>Tag %1 deleted.</source>
        <translation>已删除标签 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2056"/>
        <source>Checked out %1.</source>
        <translation>已检出 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2060"/>
        <source>Remote %1 added.</source>
        <translation>已添加远程仓库 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2064"/>
        <source>Remote %1 removed.</source>
        <translation>已移除远程仓库 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2068"/>
        <source>Remote %1 URL updated.</source>
        <translation>已更新远程仓库 %1 的 URL。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2104"/>
        <source>%1 now tracks %2.</source>
        <translation>%1 现在跟踪 %2。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2153"/>
        <source>VCS operation completed.</source>
        <translation>VCS 操作已完成。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2173"/>
        <source>The VCS operation failed.</source>
        <translation>VCS 操作失败。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2174"/>
        <source>The VCS operation failed: %1</source>
        <translation>VCS 操作失败：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2180"/>
        <source>Nothing was written.</source>
        <translation>未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_panel.cpp" line="2194"/>
        <source>Commit cancelled; nothing was written.</source>
        <translation>已取消提交，未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_source.cpp" line="33"/>
        <source>Git</source>
        <translation>Git</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_source.cpp" line="35"/>
        <source>Subversion</source>
        <translation>Subversion</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_source.cpp" line="39"/>
        <source>Unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_source.cpp" line="46"/>
        <source>added</source>
        <translation>新增</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_source.cpp" line="48"/>
        <source>modified</source>
        <translation>修改</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_source.cpp" line="50"/>
        <source>deleted</source>
        <translation>删除</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_source.cpp" line="52"/>
        <source>renamed</source>
        <translation>重命名</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_source.cpp" line="54"/>
        <source>conflict</source>
        <translation>冲突</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_source.cpp" line="56"/>
        <source>unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_integration.cpp" line="73"/>
        <source>Working tree</source>
        <translation>工作树</translation>
    </message>
    <message>
        <source>Project History</source>
        <translation>项目历史</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_integration.cpp" line="74"/>
        <source>History</source>
        <translation>历史</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="81"/>
        <source>Git records a deletion when the deleted file is staged; there is no separate remove operation.</source>
        <translation>Git 在对已删除文件执行暂存时记录删除；没有单独的 remove 操作。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="87"/>
        <source>Git updates with Pull (or Fetch).</source>
        <translation>Git 通过 Pull（或 Fetch）进行更新。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="106"/>
        <source>Subversion has no staging area: changed files are committed directly from the working copy.</source>
        <translation>Subversion 没有暂存区：更改直接从工作副本提交。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="113"/>
        <source>Subversion has no remote-tracking branches to fetch.</source>
        <translation>Subversion 没有可 fetch 的远程跟踪分支。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="116"/>
        <source>Subversion updates the working copy in place; use Update.</source>
        <translation>Subversion 就地更新工作副本；请使用 Update。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="120"/>
        <source>Subversion has no push: a commit publishes directly to the repository the working copy is bound to.</source>
        <translation>Subversion 没有 push：提交会直接发布到工作副本所绑定的仓库。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="124"/>
        <source>Branches in Subversion are repository-side copies; branch creation is not part of this build&apos;s accepted Subversion surface.</source>
        <translation>Subversion 的分支是仓库端拷贝；本构建接受的 Subversion 功能面不包含创建分支。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="129"/>
        <source>Tags in Subversion are repository-side copies; tag creation is not part of this build&apos;s accepted Subversion surface.</source>
        <translation>Subversion 的标签是仓库端拷贝；本构建接受的 Subversion 功能面不包含创建标签。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="134"/>
        <source>A Subversion working copy is bound to one URL; there is no remote set to add or remove.</source>
        <translation>Subversion 工作副本绑定到单一 URL；不存在可添加或移除的远程集合。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="138"/>
        <source>Stashes and linked worktrees are Git concepts; a Subversion working copy is a single directory.</source>
        <translation>stash 与关联工作树是 Git 的概念；Subversion 工作副本是单一目录。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="142"/>
        <source>Subversion has no multi-step merge or rebase to continue; conflicts are resolved per file and then committed.</source>
        <translation>Subversion 没有可继续的多步合并或变基；冲突按文件解决后再提交。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="147"/>
        <source>Subversion has no multi-step merge or rebase to abort; revert restores a conflicted or modified file.</source>
        <translation>Subversion 没有可中止的多步合并或变基；revert 可还原冲突或已修改的文件。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="151"/>
        <source>The history view reads Git&apos;s log; Subversion&apos;s log (available in svn 1.14.5) is outside this build&apos;s accepted read set.</source>
        <translation>历史视图读取 Git 日志；Subversion 日志（svn 1.14.5 可用）不在本构建接受的读取范围内。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="170"/>
        <source>Open a Git or Subversion working tree first.</source>
        <translation>请先打开 Git 或 Subversion 工作副本。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="186"/>
        <source>This action is not part of the VCS panel.</source>
        <translation>此操作不属于 VCS 面板。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="193"/>
        <source>Git: staging, commits, remotes, branches, tags, stashes, worktrees and conflict resolution are available.</source>
        <translation>Git：暂存、提交、远程、分支、标签、stash、工作树与冲突解决均可用。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="197"/>
        <source>Subversion: add, commit, revert, remove and update are available. Staging, fetches, pushes, branches, tags, remotes, stashes, worktrees and conflict continuation are not — hover a disabled action for its reason.</source>
        <translation>Subversion：add、commit、revert、remove、update 可用。暂存、fetch、push、分支、标签、远程、stash、工作树与冲突继续不可用——将鼠标悬停在禁用的操作上可查看原因。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vcs/vcs_capabilities.cpp" line="204"/>
        <source>Open a Git or Subversion working tree to enable the actions.</source>
        <translation>打开 Git 或 Subversion 工作副本以启用这些操作。</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="90"/>
        <source>Diagnostic %1/%2 - %3: %4</source>
        <translation>诊断 %1/%2 - %3：%4</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/diagnostics_annotations.h" line="58"/>
        <source>error</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/diagnostics_annotations.h" line="60"/>
        <source>warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/diagnostics_annotations.h" line="62"/>
        <source>information</source>
        <translation>信息</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/diagnostics_annotations.h" line="64"/>
        <source>hint</source>
        <translation>提示</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/diagnostics_annotations.h" line="66"/>
        <source>problem</source>
        <translation>问题</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="433"/>
        <source> · %1 filelist</source>
        <translation> · %1 个文件列表</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="434"/>
        <source> · %1 filelists</source>
        <translation> · %1 个文件列表</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="439"/>
        <source> · %1 variable</source>
        <translation> · %1 个变量</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="440"/>
        <source> · %1 variables</source>
        <translation> · %1 个变量</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="444"/>
        <source> · %1 line skipped</source>
        <translation> · 跳过 %1 行</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="445"/>
        <source> · %1 lines skipped</source>
        <translation> · 跳过 %1 行</translation>
    </message>
    <message>
        <location filename="../src/app/ux_selftest.cpp" line="422"/>
        <location filename="../src/editor/kernel/lsp_actions.cpp" line="346"/>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2969"/>
        <source>Go to &amp;Definition</source>
        <translation>跳转到定义(&amp;D)</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="20"/>
        <source>verible-verilog-lint was not found: no autofix is possible</source>
        <translation>未找到 verible-verilog-lint：无法自动修复</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="47"/>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="130"/>
        <source>the fixed copy could not be read back</source>
        <translation>无法读回修复后的副本</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="53"/>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="136"/>
        <source>the lint tool crashed during autofix</source>
        <translation>lint 工具在自动修复期间崩溃</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="84"/>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="281"/>
        <source>this diagnostic carries no rule id, so no autofix can be selected</source>
        <translation>此诊断没有规则 id，因此无法选择自动修复</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="90"/>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="295"/>
        <source>no temporary directory is available</source>
        <translation>没有可用的临时目录</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="102"/>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="318"/>
        <source>the temporary copy could not be written</source>
        <translation>无法写入临时副本</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="118"/>
        <source>the lint tool could not be started: %1</source>
        <translation>无法启动 lint 工具：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="125"/>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="356"/>
        <source>the autofix run timed out</source>
        <translation>自动修复运行超时</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="348"/>
        <source>the lint tool could not be started</source>
        <translation>无法启动 lint 工具</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostic_hover.cpp" line="55"/>
        <source>Error</source>
        <translation>错误</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostic_hover.cpp" line="57"/>
        <source>Warning</source>
        <translation>警告</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostic_hover.cpp" line="59"/>
        <source>Information</source>
        <translation>信息</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostic_hover.cpp" line="61"/>
        <source>Hint</source>
        <translation>提示</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostic_hover.cpp" line="63"/>
        <source>Diagnostic</source>
        <translation>诊断</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostic_hover.cpp" line="81"/>
        <source>this backend offers no autofix for this diagnostic</source>
        <translation>此后端不为此诊断提供自动修复</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostic_hover.cpp" line="91"/>
        <source>Checking for an automatic fix…</source>
        <translation>正在检查自动修复…</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostic_hover.cpp" line="92"/>
        <location filename="../src/workspace/diagnostics/diagnostic_hover.cpp" line="136"/>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1694"/>
        <source>No automatic fix: %1</source>
        <translation>无自动修复：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostic_hover.cpp" line="116"/>
        <source>Fix</source>
        <translation>修复</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/project_lint_notice.cpp" line="94"/>
        <source>&lt;a href=&quot;jump&quot;&gt;⚠ %1 project error(s) — click to jump&lt;/a&gt;</source>
        <translation>&lt;a href=&quot;jump&quot;&gt;⚠ %1 个工程错误——点击跳转&lt;/a&gt;</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/project_lint_notice.cpp" line="98"/>
        <source>The automatic project lint found %1 error(s). Each click jumps to the next one.</source>
        <translation>自动工程 lint 发现 %1 个错误。每次点击跳转到下一个。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/project_lint_notice.cpp" line="144"/>
        <source>Project lint errors</source>
        <translation>工程 lint 错误</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/project_lint_notice.cpp" line="173"/>
        <source>The project lint reported %1 error(s). Double-click one to jump to it.</source>
        <translation>工程 lint 报告了 %1 个错误。双击其中一条即可跳转。</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_catalog.cpp" line="51"/>
        <location filename="../src/workspace/module_tree/module_tree_integration.cpp" line="182"/>
        <source>module catalog: %1</source>
        <translation>模块目录：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_catalog.cpp" line="54"/>
        <source>no module catalog yet</source>
        <translation>尚无模块目录</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_catalog.cpp" line="62"/>
        <source>%1 · %2 module(s) · %3 top(s) · %4 ms · %5 KiB peak</source>
        <translation>%1 · %2 个模块 · %3 个顶层 · %4 ms · %5 KiB 峰值</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_catalog.cpp" line="71"/>
        <source> · ⚠ %1</source>
        <translation> · ⚠ %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_catalog.cpp" line="74"/>
        <source> · top: %1</source>
        <translation> · 顶层：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_catalog.cpp" line="120"/>
        <source>the ABI reported no type string for this port</source>
        <translation>ABI 未报告此端口的类型字符串</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_catalog.cpp" line="141"/>
        <source>the type `%1` has an unclosed packed dimension</source>
        <translation>类型 `%1` 存在未闭合的打包维度</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_catalog.cpp" line="149"/>
        <source>the packed range `[%1]` in `%2` is not a literal msb:lsb pair, so the width cannot be derived</source>
        <translation>`%2` 中的打包范围 `[%1]` 不是字面量 msb:lsb 对，因此无法推导位宽</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_catalog.cpp" line="161"/>
        <source>the packed range `[%1]` in `%2` is too large to represent</source>
        <translation>`%2` 中的打包范围 `[%1]` 过大，无法表示</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_catalog.cpp" line="169"/>
        <source>the packed dimensions in `%1` exceed the supported width</source>
        <translation>`%1` 中的打包维度超出支持的位宽</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_hierarchy.cpp" line="88"/>
        <source>depth limit %1 reached — this module&apos;s children are not expanded</source>
        <translation>已达到深度上限 %1——此模块的子模块未展开</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_hierarchy.cpp" line="102"/>
        <location filename="../src/workspace/module_tree/module_hierarchy.cpp" line="157"/>
        <source>the module tree was truncated at %1 rows</source>
        <translation>模块树在 %1 行处被截断</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_hierarchy.cpp" line="111"/>
        <source>cycle: %1 is already an ancestor of this row — not expanded</source>
        <translation>循环：%1 已是本行的祖先——未展开</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_hierarchy.cpp" line="127"/>
        <source>no module definition was catalogued for `%1`</source>
        <translation>未为 `%1` 编目到模块定义</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="44"/>
        <source>cycle: %1</source>
        <translation>循环：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="46"/>
        <source>depth limit (%1) reached</source>
        <translation>已达深度上限（%1）</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="49"/>
        <source>tree truncated (%1 rows)</source>
        <translation>树已截断（%1 行）</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="94"/>
        <source>Re-run the module catalog for the whole project</source>
        <translation>为整个工程重新运行模块目录</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="100"/>
        <source>Top:</source>
        <translation>顶层：</translation>
    </message>
    <message>
        <source>Apply Top</source>
        <translation>应用顶层</translation>
    </message>
    <message>
        <source>Auto preview: %1 (awaiting Slang confirmation)</source>
        <translation>Auto 树预览：%1（等待 Slang 确认）</translation>
    </message>
    <message>
        <source>Displayed top: %1</source>
        <translation>当前树顶层：%1</translation>
    </message>
    <message>
        <source>No module tree displayed</source>
        <translation>当前未显示模块树</translation>
    </message>
    <message>
        <source>Draft top: %1 (not applied)</source>
        <translation>待应用顶层：%1</translation>
    </message>
    <message>
        <source>Catalog failed for top %1: %2</source>
        <translation>顶层 %1 的模块目录生成失败：%2</translation>
    </message>
    <message>
        <source>Top timed out: %1</source>
        <translation>顶层构建超时：%1</translation>
    </message>
    <message>
        <source>Top failed: %1</source>
        <translation>顶层构建失败：%1</translation>
    </message>
    <message>
        <source>Unknown top: %1</source>
        <translation>未知顶层：%1</translation>
    </message>
    <message>
        <source>Top not built: %1</source>
        <translation>尚未构建顶层：%1</translation>
    </message>
    <message>
        <source>Building top: %1
Queued top: %2</source>
        <translation>正在构建顶层：%1
排队中的顶层：%2</translation>
    </message>
    <message>
        <source>Building top: %1</source>
        <translation>正在构建顶层：%1</translation>
    </message>
    <message>
        <source>Top cancelled: %1</source>
        <translation>已取消顶层：%1</translation>
    </message>
    <message>
        <source>Queued top cancelled: %1</source>
        <translation>已取消排队顶层：%1</translation>
    </message>
    <message>
        <source>Elapsed: %1</source>
        <translation>已用时间：%1</translation>
    </message>
    <message>
        <source>Queued top: %1</source>
        <translation>排队中的顶层：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="107"/>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="491"/>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="536"/>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="540"/>
        <source>Auto</source>
        <translation>自动</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="108"/>
        <source>Top module for the module tree and the lint scope (empty = Auto)</source>
        <translation>模块树与 lint 范围使用的顶层模块（留空 = 自动）</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="118"/>
        <source>Filter modules…</source>
        <translation>过滤模块…</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="126"/>
        <source>Module</source>
        <translation>模块</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="127"/>
        <source>Instantiations</source>
        <translation>例化次数</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="128"/>
        <source>Definition</source>
        <translation>定义位置</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="151"/>
        <source>nothing to refresh: no catalog client</source>
        <translation>无可刷新内容：没有模块目录客户端</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="193"/>
        <source>No top module: every catalogued module is instantiated by another module, so the hierarchy has no root.</source>
        <translation>无顶层模块：所有已编目的模块都被其他模块例化，因此层次结构没有根。</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="201"/>
        <source>
root: %1</source>
        <translation>
根目录：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="205"/>
        <source>Module tree ready — double-click a module to open its declaration.</source>
        <translation>模块树就绪——双击模块即可打开其声明。</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="294"/>
        <source>Double-click: open this module&apos;s declaration</source>
        <translation>双击：打开此模块的声明</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="428"/>
        <source>this marker row has no location</source>
        <translation>此标记行没有位置</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="439"/>
        <source>%1 has no definition position in the module catalog, so nothing was opened</source>
        <translation>%1 在模块目录中没有定义位置，因此未打开任何内容</translation>
    </message>
    <message>
        <location filename="../src/workspace/module_tree/module_tree_panel.cpp" line="446"/>
        <source>%1 definition</source>
        <translation>%1 的定义</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/project_replace.cpp" line="400"/>
        <source>replace is unavailable: this build does not link the atomic save path</source>
        <translation>替换不可用：此构建未链接原子保存路径</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/project_replace.cpp" line="405"/>
        <source>replace refused: the operation has no query, so the ranges cannot be verified; nothing was written</source>
        <translation>替换被拒绝：该操作没有查询，无法校验范围；未写入任何内容</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/project_replace.cpp" line="409"/>
        <source>replace refused: the hit list has no frozen scan identity; nothing was written</source>
        <translation>替换被拒绝：命中列表没有冻结的扫描标识；未写入任何内容</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/project_replace.cpp" line="417"/>
        <source>replace: %1: line %2 belongs to a different search; nothing was written to that file (run the search again)</source>
        <translation>替换：%1：第 %2 行属于另一次搜索；该文件未写入任何内容（请重新搜索）</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/project_replace.cpp" line="449"/>
        <source>replace: %1: line %2 is not covered by the frozen scan snapshot; nothing was written to that file (run the search again)</source>
        <translation>替换：%1：第 %2 行不在冻结的扫描快照范围内；该文件未写入任何内容（请重新搜索）</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/project_replace.cpp" line="467"/>
        <source>replace: %1: line %2: the document was written while the scan was running, so the hit positions may be stale; nothing was written to that file (run the search again)</source>
        <translation>替换：%1：第 %2 行：扫描运行期间文档被写入，命中位置可能已失效；该文件未写入任何内容（请重新搜索）</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/project_replace.cpp" line="483"/>
        <source>replace: %1: line %2: the document changed after the scan (size or modification time); nothing was written to that file (run the search again)</source>
        <translation>替换：%1：第 %2 行：扫描之后文档发生变化（大小或修改时间）；该文件未写入任何内容（请重新搜索）</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/project_replace.cpp" line="505"/>
        <source>replace: %1: line %2: the document changed while it was being read; nothing was written to that file (run the search again)</source>
        <translation>替换：%1：第 %2 行：读取期间文档发生变化；该文件未写入任何内容（请重新搜索）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_controller.cpp" line="166"/>
        <source>cancelled — %1/%2 file(s)</source>
        <translation>已取消 — %1/%2 文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_controller.cpp" line="628"/>
        <source>%1/%2 file(s) scanned — %3 CLI diagnostics</source>
        <translation>%1/%2 文件已扫描 — %3 条 CLI 诊断</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_backend.cpp" line="51"/>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="80"/>
        <source>FIM request was not accepted by the Rust service</source>
        <translation>FIM 请求未被 Rust 服务接受</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_backend.cpp" line="71"/>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="49"/>
        <source>FIM timed out (%1 ms without a result)</source>
        <translation>FIM 超时（%1 ms 无结果）</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_backend.cpp" line="79"/>
        <source>FIM service unavailable (could not create the Rust handle)</source>
        <translation>FIM 服务不可用（无法创建 Rust 句柄）</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_backend.cpp" line="91"/>
        <source>FIM request was not accepted by the Rust service: %1</source>
        <translation>FIM 请求未被 Rust 服务接受：%1</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_backend.cpp" line="127"/>
        <source>FIM failed: %1</source>
        <translation>FIM 失败：%1</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_backend.cpp" line="130"/>
        <source>FIM poll failed (state %1)</source>
        <translation>FIM 轮询异常（state %1）</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="19"/>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="29"/>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="112"/>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="154"/>
        <source>FIM disabled (off by default)</source>
        <translation>FIM 未启用（默认关闭）</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="20"/>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="30"/>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="98"/>
        <source>FIM unavailable (no Rust service linked)</source>
        <translation>FIM 不可用（未链接 Rust 服务）</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="66"/>
        <source>FIM unavailable (no Rust service linked; no request was sent)</source>
        <translation>FIM 不可用（未链接 Rust 服务；未发出请求）</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="84"/>
        <source>FIM request in flight…</source>
        <translation>FIM 请求中…</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="109"/>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="151"/>
        <source>FIM suggestion ready</source>
        <translation>FIM 建议就绪</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="109"/>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="151"/>
        <source>FIM returned an empty suggestion</source>
        <translation>FIM 返回空建议</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="115"/>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="157"/>
        <source>FIM failed (no details)</source>
        <translation>FIM 失败（无详情）</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="118"/>
        <source>FIM request went stale</source>
        <translation>FIM 请求已失效</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="136"/>
        <source>FIM request cancelled</source>
        <translation>FIM 请求已取消</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="160"/>
        <source>FIM unknown state</source>
        <translation>FIM 未知状态</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="174"/>
        <source>FIM suggestion invalidated (typing continued)</source>
        <translation>FIM 建议已作废（继续输入）</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="185"/>
        <source>FIM suggestion accepted</source>
        <translation>FIM 已接受建议</translation>
    </message>
    <message>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="197"/>
        <location filename="../src/editor/fim/fim_inline_completion.cpp" line="203"/>
        <source>FIM cancelled</source>
        <translation>FIM 已取消</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/fim_wiring.cpp" line="282"/>
        <source>FIM timed out (%1 ms without a result; cancelled)</source>
        <translation>FIM 超时（%1 ms 无结果，已取消）</translation>
    </message>
    <message>
        <location filename="../src/common/file_status.h" line="78"/>
        <source>Has errors</source>
        <translation>有错误</translation>
    </message>
    <message>
        <location filename="../src/common/file_status.h" line="80"/>
        <source>Warnings only</source>
        <translation>仅有警告</translation>
    </message>
    <message>
        <location filename="../src/common/file_status.h" line="82"/>
        <source>Analysed: no problems found</source>
        <translation>已分析：未发现问题</translation>
    </message>
    <message>
        <location filename="../src/common/file_status.h" line="84"/>
        <source>Not analysed yet (queued, or excluded because the buffer has unsaved changes)</source>
        <translation>尚未分析（排队中，或因缓冲区有未保存的更改而排除）</translation>
    </message>
    <message>
        <source>the settings store did not answer</source>
        <translation>设置存储没有响应</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="246"/>
        <source>  - preview truncated; applying this file is refused</source>
        <translation>  - 预览已被截断；拒绝应用此文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="286"/>
        <source> A truncated file refuses its own apply (no partial plan).</source>
        <translation> 被截断的文件会拒绝自身的应用（不产生部分计划）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="330"/>
        <source> The cancel arrived after the apply had finished; the rename stands.</source>
        <translation> 取消在应用完成之后才到达；重命名已生效。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="300"/>
        <source> [the engine reason reached the C ABI's 255-byte cap; the declaration list above may be cut]</source>
        <translation> [引擎给出的原因已达到 C ABI 的 255 字节上限；上面的声明列表可能被截断]</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_controller.cpp" line="81"/>
        <source> · waiver: the registered waiver file is applied by the project pass only; the language-server rows do not apply it</source>
        <translation> · 豁免：已注册的豁免文件只由工程整体检查生效；语言服务器返回的行不应用它</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="497"/>
        <source>"%1" contains a control character or a double quote</source>
        <translation>“%1”包含控制字符或双引号</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="531"/>
        <source>"%1" is already a define</source>
        <translation>“%1”已是宏定义</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="509"/>
        <source>"%1" is already an include dir</source>
        <translation>“%1”已是包含目录</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="521"/>
        <source>"%1" is not NAME or NAME=VALUE (the name must be an identifier)</source>
        <translation>“%1”不是 NAME 或 NAME=VALUE（名称必须是标识符）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="493"/>
        <source>%1 is not a project entry (it comes from a filelist, vedit.toml or the tools page)</source>
        <translation>%1 不是工程条目（它来自 filelist、vedit.toml 或工具页面）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/ffi_backends.cpp" line="1120"/>
        <source>%1 refused the selection</source>
        <translation>%1 拒绝了所选内容</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="362"/>
        <source>%1: %2 - the apply job did not start, so nothing was written.</source>
        <translation>%1：%2 — 应用作业未启动，因此没有写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="3898"/>
        <source>&amp;Waive Diagnostic…</source>
        <translation>豁免诊断(&amp;W)…</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="491"/>
        <source>A define cannot be empty</source>
        <translation>宏定义不能为空</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="476"/>
        <source>A rename job is running: press Cancel job to stop it, then close.</source>
        <translation>重命名作业正在运行：请按“取消作业”停止它，然后关闭。</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="564"/>
        <source>Add Define</source>
        <translation>添加宏定义</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="292"/>
        <source>Add Define…</source>
        <translation>添加宏定义…</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="549"/>
        <source>Add Include Dir</source>
        <translation>添加包含目录</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="272"/>
        <source>Add Include Dir…</source>
        <translation>添加包含目录…</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="476"/>
        <source>Added -D %1</source>
        <translation>已添加 -D %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="449"/>
        <source>Added -I %1</source>
        <translation>已添加 -I %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vhdl/vhdl_integration.cpp" line="283"/>
        <source>Already formatted (VSG)</source>
        <translation>已是格式化状态（VSG）</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_model.cpp" line="490"/>
        <source>An include dir cannot be empty</source>
        <translation>包含目录不能为空</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="319"/>
        <source>Applied %1 in %2; verified=%3. The files hold the new name.</source>
        <translation>已在 %2 中应用 %1；verified=%3。文件已持有新名称。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="344"/>
        <source>Apply failed at %1: </source>
        <translation>应用在 %1 处失败：</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="342"/>
        <source>Apply failed: </source>
        <translation>应用失败：</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1976"/>
        <source>Apply the fix?</source>
        <translation>应用此修复？</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="218"/>
        <source>Applying atomically: every planned file is written, or every written file is restored.</source>
        <translation>原子应用：要么写入全部计划文件，要么恢复所有已写入的文件。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="155"/>
        <source>Cancel job</source>
        <translation>取消作业</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="390"/>
        <source>Cancel requested - waiting for the job to stop...</source>
        <translation>已请求取消 — 正在等待作业停止…</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="311"/>
        <source>Cancelled while planning: nothing was written.</source>
        <translation>在规划阶段取消：没有写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="381"/>
        <source>Cancelled, but at least one file could not be restored; inspect the project before retrying.</source>
        <translation>已取消，但至少有一个文件无法恢复；重试前请先检查工程。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="378"/>
        <source>Cancelled: nothing was renamed (every written file was restored).</source>
        <translation>已取消：没有重命名任何内容（所有已写入的文件均已恢复）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="375"/>
        <source>Cancelled: nothing was renamed; no file was written.</source>
        <translation>已取消：没有重命名任何内容；没有写入任何文件。</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="565"/>
        <source>Define (NAME or NAME=VALUE):</source>
        <translation>宏定义（NAME 或 NAME=VALUE）：</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="550"/>
        <source>Directory (relative paths resolve against the project root):</source>
        <translation>目录（相对路径相对于工程根目录解析）：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1278"/>
        <source>Environment</source>
        <translation>环境</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/toolchain.cpp" line="372"/>
        <source>Fix: bundle `vhdl_ls`/`ghdl`/`vsg` in the product's bin/ next to vd-app (bash packaging/runtime/build-vhdl-payload.sh), install them on PATH, or set VEDIT_VHDL_LS / VEDIT_GHDL / VEDIT_VSG.</source>
        <translation>修复：把 `vhdl_ls`/`ghdl`/`vsg` 随包放进产品 bin/（与 vd-app 同级，`bash packaging/runtime/build-vhdl-payload.sh`），或安装到 PATH，或设置 VEDIT_VHDL_LS / VEDIT_GHDL / VEDIT_VSG。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vhdl/vhdl_integration.cpp" line="313"/>
        <source>Formatted with VSG (VHDL)</source>
        <translation>已用 VSG 格式化（VHDL）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/toolchain.cpp" line="357"/>
        <source>GHDL analysis and the merged GHDL+VSG VHDL lint are unavailable</source>
        <translation>GHDL 分析与合并的 GHDL+VSG VHDL Lint 不可用</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/toolchain.cpp" line="355"/>
        <source>GHDL+VSG VHDL lint is unavailable</source>
        <translation>GHDL+VSG VHDL Lint 不可用</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1280"/>
        <source>Import variables from your shell; a project value overrides a global value with the same name.</source>
        <translation>从 Shell 导入变量；同名时工程值优先于全局值。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="270"/>
        <source>Index warnings: </source>
        <translation>索引警告：</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="114"/>
        <source>Not renamable by this engine (each class is refused WHOLE - this product never falls back to text replacement):</source>
        <translation>此引擎无法重命名的类别（每一类都整体拒绝——本产品从不退化为文本替换）：</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="277"/>
        <source>Plan ready: %1 in %2. Review every file:line above, then Apply once.</source>
        <translation>计划就绪：%2 中有 %1。请逐条检查上面的 文件:行，然后应用一次。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="210"/>
        <source>Planning the rename: indexing the project and resolving `%1`...</source>
        <translation>正在规划重命名：索引工程并解析“%1”…</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="150"/>
        <source>Preview</source>
        <translation>预览</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="126"/>
        <source>Preview first, then Apply once. Apply writes every file or none; Cancel and closing this dialog write nothing.</source>
        <translation>请先预览，再应用一次。应用会写入全部文件或一个都不写；取消和关闭此对话框不会写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="274"/>
        <source>Remove</source>
        <translation>移除</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="518"/>
        <source>Removed -D %1; re-expanding</source>
        <translation>已移除 -D %1；正在重新展开</translation>
    </message>
    <message>
        <location filename="../src/workspace/project/project_panel.cpp" line="499"/>
        <source>Removed -I %1; re-expanding</source>
        <translation>已移除 -I %1；正在重新展开</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_context_menu.cpp" line="132"/>
        <source>Rename Symbol in &amp;Project…</source>
        <translation>在工程中重命名符号(&amp;P)…</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="65"/>
        <source>Rename Symbol in Project</source>
        <translation>在工程中重命名符号</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="188"/>
        <source>Rename `%1` across the project. Every planned site is listed by file:line with its before/after text.</source>
        <translation>在工程范围内重命名“%1”。每个计划修改点都会按 文件:行 列出修改前后的文本。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="786"/>
        <source>Rename apply refused: %1</source>
        <translation>重命名应用被拒绝：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="66"/>
        <source>Rename is unavailable: the slang binary was not found (bundled, PATH or VEDIT_SLANG).</source>
        <translation>重命名不可用：未找到 slang 可执行文件（随包、PATH 或 VEDIT_SLANG）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="331"/>
        <source>Rename is unavailable: this build carries no service layer (vd-ffi).</source>
        <translation>重命名不可用：此构建不含服务层（vd-ffi）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="336"/>
        <source>Rename is unavailable: this build carries no toolchain resolver.</source>
        <translation>重命名不可用：此构建不含工具链解析器。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="81"/>
        <source>Rename is waiting for the project file set (the scan has not finished yet).</source>
        <translation>重命名正在等待工程文件集（扫描尚未完成）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="58"/>
        <source>Rename needs a Verilog/SystemVerilog file (%1); %2 is not one.</source>
        <translation>重命名需要 Verilog/SystemVerilog 文件（%1）；%2 不是。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="52"/>
        <source>Rename needs an open document.</source>
        <translation>重命名需要已打开的文档。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="72"/>
        <source>Rename needs an open project folder (the index is engineering-wide).</source>
        <translation>重命名需要已打开的工程文件夹（索引覆盖整个工程）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="438"/>
        <source>Rename needs the cursor on a SystemVerilog identifier.</source>
        <translation>重命名需把光标放在 SystemVerilog 标识符上。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="775"/>
        <source>Rename preview refused: %1</source>
        <translation>重命名预览被拒绝：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="343"/>
        <source>Rename the symbol at the cursor across the project (slang AST index)</source>
        <translation>在工程范围内重命名光标处的符号（slang AST 索引）</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="420"/>
        <source>Rename: a rename job is already in progress.</source>
        <translation>重命名：已有一个重命名作业正在进行。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2550"/>
        <source>Select a diagnostic in the Diagnostics panel (or put the caret on one) first.</source>
        <translation>请先在诊断面板中选择一条诊断（或把光标放在某条诊断上）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1263"/>
        <source>Settings problems:</source>
        <translation>设置问题：</translation>
    </message>
    <message>
        <location filename="../src/workspace/vhdl/vhdl_integration.cpp" line="296"/>
        <source>The buffer changed while VSG ran; nothing was applied.</source>
        <translation>VSG 运行期间缓冲区发生了变化；未应用任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/vhdl/vhdl_integration.cpp" line="314"/>
        <source>The formatting could not be applied: the document refused the edit (is it read-only?)</source>
        <translation>无法应用格式化：文档拒绝了此次编辑（是只读文件吗？）</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/editor_context_menu.cpp" line="142"/>
        <source>The project-wide rename command is not installed in this build.</source>
        <translation>此构建未安装工程范围的重命名命令。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1977"/>
        <source>The stored --autofix mode is `inplace`, so verible-verilog-lint rewrites the file. Apply the fix for `%1` to this document? It becomes one undoable edit; the file changes when you save.</source>
        <translation>已存储的 --autofix 模式为 `inplace`，因此 verible-verilog-lint 会改写文件。要把 `%1` 的修复应用到本文档吗？它会成为一次可撤销的编辑；保存时文件才会改变。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2291"/>
        <source>The waiver was written but could not be registered: %1</source>
        <translation>豁免已写入但无法注册：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="438"/>
        <source>This build has no rename job: the preview cannot start.</source>
        <translation>此构建没有重命名作业：预览无法启动。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1999"/>
        <source>This build has no waiver service, so it cannot generate a waiver.</source>
        <translation>此构建没有豁免服务，因此无法生成豁免。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="432"/>
        <source>Type the new name first: the preview needs the target identifier.</source>
        <translation>请先输入新名称：预览需要目标标识符。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="172"/>
        <source>Type the new name, then Preview. Nothing is written before Apply.</source>
        <translation>输入新名称，然后预览。应用之前不会写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/toolchain.cpp" line="351"/>
        <source>VHDL diagnostics, hover and go-to-definition are unavailable</source>
        <translation>VHDL 诊断、悬停与转到定义不可用</translation>
    </message>
    <message>
        <location filename="../src/workspace/vhdl/vhdl_integration.cpp" line="272"/>
        <source>VHDL formatting failed: %1</source>
        <translation>VHDL 格式化失败：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vhdl/vhdl_integration.cpp" line="492"/>
        <source>VHDL language configuration: %1</source>
        <translation>VHDL 语言配置：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vhdl/vhdl_integration.cpp" line="446"/>
        <source>VHDL language server: %1</source>
        <translation>VHDL 语言服务器：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vhdl/vhdl_integration.cpp" line="435"/>
        <source>VHDL library configuration rejected: %1</source>
        <translation>VHDL 库配置被拒绝：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vhdl/vhdl_integration.cpp" line="214"/>
        <source>VHDL lint: %1</source>
        <translation>VHDL Lint：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/vhdl/vhdl_integration.cpp" line="217"/>
        <source>VHDL lint: %1 is not installed, so its half is missing</source>
        <translation>VHDL Lint：%1 未安装，因此缺少它负责的那一半</translation>
    </message>
    <message>
        <location filename="../src/workspace/vhdl/vhdl_integration.cpp" line="54"/>
        <source>VHDL tools missing: %1 — %2 Fix: bin/, PATH, or VEDIT_VHDL_LS/VEDIT_GHDL/VEDIT_VSG.</source>
        <translation>缺少 VHDL 工具：%1 — %2 修复：bin/、PATH，或 VEDIT_VHDL_LS/VEDIT_GHDL/VEDIT_VSG。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/toolchain.cpp" line="385"/>
        <source>VHDL tools unavailable: %1 not found (bundled, local checkout, imported vars, PATH and env all empty). Impact: %2 %3</source>
        <translation>VHDL 工具不可用：未找到 %1（随包、本地检出、导入变量、PATH 与环境全部为空）。影响：%2 %3</translation>
    </message>
    <message>
        <location filename="../src/workspace/vhdl/vhdl_integration.cpp" line="90"/>
        <source>VHDL tools unavailable: this build has no diagnostics lane, so no toolchain can be resolved.</source>
        <translation>VHDL 工具不可用：此构建没有诊断通道，因此无法解析工具链。</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2381"/>
        <source>Waive with slang ([[waivers]])</source>
        <translation>用 slang 豁免（[[waivers]]）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2376"/>
        <source>Waive with verible-verilog-lint</source>
        <translation>用 verible-verilog-lint 豁免</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2227"/>
        <source>Waiver failed: %1</source>
        <translation>豁免失败：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2186"/>
        <source>Waiver refused: %1</source>
        <translation>豁免被拒绝：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2307"/>
        <source>Waiver written to %1</source>
        <translation>豁免已写入 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="174"/>
        <source>`%1` is not a slang warning option name (letters, digits, `_`, `-`)</source>
        <translation>“%1”不是 slang 警告选项名（字母、数字、`_`、`-`）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="475"/>
        <source>`%1` is not a verible autofix mode (expected no, patch, patch-interactive, inplace, inplace-interactive or generate-waiver)</source>
        <translation>“%1”不是 verible 自动修复模式（期望 no、patch、patch-interactive、inplace、inplace-interactive 或 generate-waiver）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="193"/>
        <source>`%1` is not a verible rule id (letters, digits, `_`, `-`)</source>
        <translation>“%1”不是 verible 规则 id（字母、数字、`_`、`-`）</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="39"/>
        <source>instance name - the instance prefix of a hierarchical reference (`u_a.sig`) has no AST binding, so the rename would leave it behind</source>
        <translation>实例名——层次化引用（“u_a.sig”）的实例前缀没有 AST 绑定，重命名会把它留下未改</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="304"/>
        <source>line %1: `%2` is outside a `[[waivers]]` table</source>
        <translation>第 %1 行：“%2”位于 `[[waivers]]` 表之外</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="320"/>
        <source>line %1: `%2` must be a quoted string, found `%3`</source>
        <translation>第 %1 行：“%2”必须是带引号的字符串，实际为“%3”</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="328"/>
        <source>line %1: `%2` repeats a scope key (exactly one `file` or `hier` is allowed per waiver)</source>
        <translation>第 %1 行：“%2”重复了作用域键（每个豁免只允许一个 `file` 或 `hier`）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="338"/>
        <source>line %1: `diagnostic` repeats a key</source>
        <translation>第 %1 行：`diagnostic` 重复了键</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="311"/>
        <source>line %1: expected `key = "value"`, found `%2`</source>
        <translation>第 %1 行：期望 `key = "value"`，实际为“%2”</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="298"/>
        <source>line %1: only `[[waivers]]` tables are allowed, found `%2`</source>
        <translation>第 %1 行：只允许 `[[waivers]]` 表，实际为“%2”</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="346"/>
        <source>line %1: unknown key `%2` — slang refuses a waiver file with an unknown key</source>
        <translation>第 %1 行：未知键“%2”——slang 会拒绝含未知键的豁免文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2193"/>
        <source>no waiver file is configured and there is no project root to create one in</source>
        <translation>未配置豁免文件，且没有可创建豁免的工程根目录</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="501"/>
        <source>no waiver job to poll</source>
        <translation>没有可轮询的豁免作业</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="36"/>
        <source>parameter/constant - a type-dimension use (`[WIDTH-1:0]`) has no AST position, so the rename would leave the dimension behind</source>
        <translation>参数/常量——类型维度用法（“[WIDTH-1:0]”）没有 AST 位置，重命名会把这个维度留下未改</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="42"/>
        <source>port connected at an instantiation - the `.port` connection label has no AST position, so the rename would leave the label behind</source>
        <translation>实例化处连接的端口——`.port` 连接标签没有 AST 位置，重命名会把这个标签留下未改</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="242"/>
        <source>replacement</source>
        <translation>替换</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="243"/>
        <source>replacements</source>
        <translation>处替换</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="350"/>
        <source>rolled back=0 - at least one file could not be restored; inspect the listed file before retrying.</source>
        <translation>rolled back=0 — 至少有一个文件无法恢复；重试前请检查所列文件。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="347"/>
        <source>rolled back=1 - every file that was already written was restored byte for byte; nothing was renamed.</source>
        <translation>rolled back=1 — 所有已写入的文件都已逐字节恢复；没有重命名任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="45"/>
        <source>symbol reached through a hierarchical reference - `u_a.sig` binds only the leaf name, never the instance path</source>
        <translation>通过层次化引用访问的符号——`u_a.sig` 只绑定叶子名称，从不绑定实例路径</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="474"/>
        <source>the Rust service layer is not available, so no waiver can be registered</source>
        <translation>Rust 服务层不可用，因此无法注册豁免</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="411"/>
        <source>the Rust service layer is not available, so no waiver can be written</source>
        <translation>Rust 服务层不可用，因此无法写入豁免</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/toolchain.cpp" line="361"/>
        <source>the VSG VHDL style rules and their --fix formatting are unavailable</source>
        <translation>VSG VHDL 风格规则及其 --fix 格式化不可用</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="1965"/>
        <source>the configured --autofix mode cannot run here</source>
        <translation>配置的 --autofix 模式在此无法运行</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="163"/>
        <source>the diagnostic names no file, so no waiver can be scoped</source>
        <translation>该诊断未指明文件，因此无法确定豁免作用域</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="588"/>
        <source>the engine rejected the apply request</source>
        <translation>引擎拒绝了应用请求</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="529"/>
        <source>the engine rejected the plan request</source>
        <translation>引擎拒绝了规划请求</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="738"/>
        <source>the engine reported a failed apply job</source>
        <translation>引擎报告应用作业失败</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="662"/>
        <source>the engine reported a failed plan job</source>
        <translation>引擎报告规划作业失败</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_preview.cpp" line="81"/>
        <source>the new SystemVerilog identifier</source>
        <translation>新的 SystemVerilog 标识符</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="496"/>
        <source>the project has no file set to index</source>
        <translation>工程没有可索引的文件集</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="480"/>
        <source>the rename needs both the current and the new identifier</source>
        <translation>重命名需要当前标识符和新标识符</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="490"/>
        <source>the service layer could not be created</source>
        <translation>无法创建服务层</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="478"/>
        <source>the settings path must not be empty to register a waiver file</source>
        <translation>注册豁免文件时设置路径不能为空</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="415"/>
        <source>the waiver file path must not be empty</source>
        <translation>豁免文件路径不能为空</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/diagnostics_integration.cpp" line="2322"/>
        <source>the waiver job failed</source>
        <translation>豁免作业失败</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="560"/>
        <source>there is no previewed plan to apply</source>
        <translation>没有可应用的已预览计划</translation>
    </message>
    <message>
        <location filename="../src/workspace/rename/rename_integration.cpp" line="547"/>
        <source>this build carries no service layer (vd-ffi)</source>
        <translation>此构建不含服务层（vd-ffi）</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="188"/>
        <source>this diagnostic carries no rule id, so it cannot be waived by verible</source>
        <translation>该诊断没有规则 id，因此无法用 verible 豁免</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="145"/>
        <source>this diagnostic has no option name (an error usually has none), so slang can only waive its whole scope — that would waive every diagnostic of the file, and VEdit refuses to widen it</source>
        <translation>该诊断没有选项名（错误通常没有），因此 slang 只能豁免其整个作用域——那会豁免该文件的每一条诊断，VEdit 拒绝这样扩大范围</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="419"/>
        <source>this entry cannot be waived</source>
        <translation>此条目无法豁免</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/ffi_backends.cpp" line="1207"/>
        <source>unavailable</source>
        <translation>不可用</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/autofix.cpp" line="439"/>
        <source>verible asks for an answer on its own stdin for this mode and VEdit has no terminal to give one: only `no`, `patch`, `inplace` and `generate-waiver` can be driven</source>
        <translation>该模式下 verible 会从自身 stdin 请求应答，而 VEdit 没有终端可以提供：只能驱动 `no`、`patch`、`inplace` 和 `generate-waiver`</translation>
    </message>
    <message>
        <location filename="../src/workspace/vhdl/vhdl_integration.cpp" line="141"/>
        <source>vhdl_ls · %1</source>
        <translation>vhdl_ls · %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/diagnostics/waiver_actions.cpp" line="356"/>
        <source>waiver %1: no scope — exactly one `file` or `hier` is required</source>
        <translation>豁免 %1：没有作用域——必须恰好指定一个 `file` 或 `hier`</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/lint_options.cpp" line="39"/>
        <source>%1 is not available: verible-verilog-lint prompts on a terminal for this mode, and the product always starts it with pipes (no TTY). Use a non-interactive mode instead.</source>
        <translation>%1 不可用：verible-verilog-lint 在此模式下会从终端请求输入，而本产品始终用管道启动它（没有 TTY）。请改用非交互模式。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/lint_options.cpp" line="113"/>
        <source>Not available: slang has no .rules.verible_lint (this is a verible-verilog-lint option).</source>
        <translation>不可用：slang 没有 .rules.verible_lint（这是 verible-verilog-lint 的选项）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/lint_options.cpp" line="118"/>
        <source>Not available: slang takes no verible waiver files (this is a verible-verilog-lint option).</source>
        <translation>不可用：slang 不接受 verible 的豁免文件（这是 verible-verilog-lint 的选项）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/lint_options.cpp" line="123"/>
        <source>Not available: slang has no automatic fixing (this is a verible-verilog-lint option).</source>
        <translation>不可用：slang 没有自动修复（这是 verible-verilog-lint 的选项）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/lint_options.cpp" line="128"/>
        <source>Not available: slang has no rule set / rule selection (this is a verible-verilog-lint option).</source>
        <translation>不可用：slang 没有规则集/规则选择（这是 verible-verilog-lint 的选项）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/lint_options.cpp" line="135"/>
        <source>Not available: verible-verilog-lint has no -W warning selection (this is a slang option).</source>
        <translation>不可用：verible-verilog-lint 没有 -W 警告选择（这是 slang 的选项）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/lint_options.cpp" line="138"/>
        <source>Not available: verible-verilog-lint has no --error-limit (this is a slang option).</source>
        <translation>不可用：verible-verilog-lint 没有 --error-limit（这是 slang 的选项）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1913"/>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1927"/>
        <source>Default (verible)</source>
        <translation>默认（verible）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1932"/>
        <source>Default (verible: auto)</source>
        <translation>默认（verible：auto）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1938"/>
        <source>Default (verible: infer)</source>
        <translation>默认（verible：infer）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1945"/>
        <source>Default (verible: wrap)</source>
        <translation>默认（verible：wrap）</translation>
    </message>
</context>
<context>
    <name>vedit::app::ApplicationShell</name>
    <message>
        <source>Compare Files…</source>
        <translation>比较文件…</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1129"/>
        <source>no project</source>
        <translation>无工程</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="558"/>
        <source>&amp;File</source>
        <translation>文件(&amp;F)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="560"/>
        <source>&amp;View</source>
        <translation>视图(&amp;V)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="562"/>
        <source>&amp;Help</source>
        <translation>帮助(&amp;H)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="583"/>
        <source>&amp;Preferences…</source>
        <translation>首选项(&amp;P)…</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="591"/>
        <source>&amp;Open…</source>
        <translation>打开(&amp;O)…</translation>
    </message>
    <message>
        <source>New Window</source>
        <translation>新建窗口</translation>
    </message>
    <message>
        <source>Could not open a new window: %1</source>
        <translation>无法打开新窗口：%1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="600"/>
        <source>Open F&amp;older…</source>
        <translation>打开文件夹(&amp;O)…</translation>
    </message>
    <message>
        <source>Close Folder</source>
        <translation>关闭文件夹</translation>
    </message>
    <message>
        <source>Recent Folders</source>
        <translation>最近使用的文件夹</translation>
    </message>
    <message>
        <source>No Recent Folders</source>
        <translation>没有最近使用的文件夹</translation>
    </message>
    <message>
        <source>Restore Last Folder on Startup</source>
        <translation>启动时恢复上次打开的文件夹</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="608"/>
        <source>S&amp;witch Project…</source>
        <translation>切换工程(&amp;W)…</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="434"/>
        <source>Open Folder</source>
        <translation>打开文件夹</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="441"/>
        <source>Cannot open %1: not a folder</source>
        <translation>无法打开 %1：不是文件夹</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="610"/>
        <source>&amp;New Empty Layout</source>
        <translation>新建空布局(&amp;N)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="616"/>
        <source>&amp;Save</source>
        <translation>保存(&amp;S)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="620"/>
        <source>Save &amp;As…</source>
        <translation>另存为(&amp;A)…</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1329"/>
        <source>Save As</source>
        <translation>另存为</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1335"/>
        <location filename="../src/app/app_shell.cpp" line="1345"/>
        <source>Save As cancelled</source>
        <translation>已取消另存为</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1340"/>
        <source>%1 is not a file path</source>
        <translation>%1 不是文件路径</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1355"/>
        <source>Saved as %1</source>
        <translation>已另存为 %1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1299"/>
        <source>Overwrite file?</source>
        <translation>覆盖文件？</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1300"/>
        <source>%1 already exists. Overwrite it?</source>
        <translation>%1 已存在。要覆盖它吗？</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1444"/>
        <location filename="../src/app/app_shell.cpp" line="1487"/>
        <source>To&amp;ggle %1 Panel</source>
        <translation>切换%1面板(&amp;G)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="628"/>
        <source>&amp;Save Session Now</source>
        <translation>立即保存会话(&amp;S)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="632"/>
        <source>&amp;Close Pane</source>
        <translation>关闭窗格(&amp;C)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="634"/>
        <source>&amp;Quit</source>
        <translation>退出(&amp;Q)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="642"/>
        <source>Split Pane &amp;Horizontally</source>
        <translation>水平分屏(&amp;H)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="644"/>
        <source>Split Pane &amp;Vertically</source>
        <translation>垂直分屏(&amp;V)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="974"/>
        <location filename="../src/app/app_shell.cpp" line="981"/>
        <source>Split the current document into two panes.</source>
        <translation>将当前文档拆分到两个窗格。</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="646"/>
        <source>&amp;Focus Next Pane</source>
        <translation>聚焦下一个窗格(&amp;F)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="648"/>
        <source>&amp;Mixed Split (demo)</source>
        <translation>混合分屏(&amp;M)（演示）</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="650"/>
        <source>&amp;Reset Layout</source>
        <translation>重置布局(&amp;R)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="723"/>
        <source>&amp;About VEdit</source>
        <translation>关于 VEdit(&amp;A)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1545"/>
        <source>● Unsaved changes</source>
        <translation>● 未保存的更改</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1547"/>
        <source>unsaved document</source>
        <translation>未保存的文档</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="417"/>
        <location filename="../src/app/app_shell.cpp" line="1550"/>
        <source>Project: %1</source>
        <translation>项目：%1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1554"/>
        <source>Theme: %1</source>
        <translation>主题：%1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1554"/>
        <source>(default)</source>
        <translation>（默认）</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1558"/>
        <source>Panes: %1 · active: %2 · tabs: %3</source>
        <translation>窗格：%1 · 活动：%2 · 标签：%3</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="370"/>
        <source>Opened %1 file(s)</source>
        <translation>已打开 %1 个文件</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="120"/>
        <source>desktop: %1</source>
        <translation>桌面：%1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="133"/>
        <source>editor: %1</source>
        <translation>编辑器：%1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="172"/>
        <location filename="../src/app/app_shell.cpp" line="173"/>
        <location filename="../src/app/app_shell.cpp" line="1641"/>
        <location filename="../src/app/app_shell.cpp" line="1642"/>
        <location filename="../src/app/app_shell.cpp" line="1725"/>
        <location filename="../src/app/app_shell.cpp" line="1726"/>
        <source>Save failed: %1</source>
        <translation>保存失败：%1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="187"/>
        <location filename="../src/app/app_shell.cpp" line="1592"/>
        <source>Close blocked: %1 has unsaved changes</source>
        <translation>已阻止关闭：%1 有未保存的更改</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="559"/>
        <location filename="../src/app/main.cpp" line="385"/>
        <source>&amp;Edit</source>
        <translation>编辑(&amp;E)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="561"/>
        <source>&amp;Project</source>
        <translation>项目(&amp;P)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="572"/>
        <source>&amp;Undo</source>
        <translation>撤销(&amp;U)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="574"/>
        <source>&amp;Redo</source>
        <translation>重做(&amp;R)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="589"/>
        <source>&amp;New</source>
        <translation>新建(&amp;N)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="626"/>
        <source>Save A&amp;ll</source>
        <translation>全部保存(&amp;L)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="658"/>
        <source>&amp;Toolbar</source>
        <translation>工具栏(&amp;T)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="667"/>
        <source>Search in &amp;Files</source>
        <translation>在文件中搜索(&amp;F)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="672"/>
        <source>&amp;Next Tab</source>
        <translation>下一个标签页(&amp;N)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="674"/>
        <source>Pre&amp;vious Tab</source>
        <translation>上一个标签页(&amp;P)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="684"/>
        <source>To&amp;ggle Files Panel</source>
        <translation>切换文件面板(&amp;G)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="685"/>
        <source>To&amp;ggle Search Panel</source>
        <translation>切换搜索面板(&amp;G)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="686"/>
        <source>To&amp;ggle Terminal Panel</source>
        <translation>切换终端面板(&amp;G)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="689"/>
        <source>To&amp;ggle Source Control Panel</source>
        <translation>切换源代码管理面板(&amp;G)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="690"/>
        <source>To&amp;ggle Outline Panel</source>
        <translation>切换大纲面板(&amp;G)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="721"/>
        <source>&amp;User Manual</source>
        <translation>用户手册(&amp;U)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="779"/>
        <source>Session saved (%1)</source>
        <translation>会话已保存（%1）</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="947"/>
        <source>Main Toolbar</source>
        <translation>主工具栏</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1053"/>
        <source>The built-in user manual could not be opened</source>
        <translation>无法打开内置用户手册</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1096"/>
        <source>Save All failed for %1 document(s)</source>
        <translation>保存全部失败：%1 个文档</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1102"/>
        <source>Saved %1 document(s); %2 untitled document(s) need Save As</source>
        <translation>已保存 %1 个文档；%2 个未命名文档需要另存为</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1107"/>
        <source>Saved %1 document(s)</source>
        <translation>已保存 %1 个文档</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1590"/>
        <source>close refused (headless): %1 has unsaved changes</source>
        <translation>已拒绝关闭（无界面）：%1 有未保存的更改</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1598"/>
        <location filename="../src/app/app_shell.cpp" line="1760"/>
        <source>Unsaved changes</source>
        <translation>未保存的更改</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1599"/>
        <source>%1 has unsaved changes.</source>
        <translation>%1 有未保存的更改。</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1602"/>
        <source>This document has no file path yet, so it cannot be saved here.</source>
        <translation>此文档尚无文件路径，无法在此保存。</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1603"/>
        <source>Close it and discard the changes?</source>
        <translation>关闭并丢弃更改？</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1605"/>
        <source>Save the document before closing, or discard the changes?</source>
        <translation>关闭前保存文档，或丢弃更改？</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1606"/>
        <source>Save</source>
        <translation>保存</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1607"/>
        <source>Discard</source>
        <translation>丢弃</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1608"/>
        <location filename="../src/app/app_shell.cpp" line="1771"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1751"/>
        <source>close refused (headless): %1 documents have unsaved changes</source>
        <translation>已拒绝关闭（无界面）：%1 个文档有未保存的更改</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1740"/>
        <location filename="../src/app/app_shell.cpp" line="1754"/>
        <source>Close blocked: %1 documents have unsaved changes</source>
        <translation>已阻止关闭：%1 个文档有未保存的更改</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1761"/>
        <source>%1 documents have unsaved changes.</source>
        <translation>%1 个文档有未保存的更改。</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1767"/>
        <source>Save all of them before continuing, or discard the changes?</source>
        <translation>继续前保存全部，或丢弃更改？</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1769"/>
        <source>Save All</source>
        <translation>全部保存</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1770"/>
        <source>Discard All</source>
        <translation>全部丢弃</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1694"/>
        <source>untitled</source>
        <translation>未命名</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1802"/>
        <source>Language not switched: restart cancelled</source>
        <translation>语言未切换：重启已取消</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1811"/>
        <source>No language store is available; the language was not changed.</source>
        <translation>无可用的语言存储；语言未更改。</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1818"/>
        <source>The interface language could not be stored.</source>
        <translation>界面语言无法保存。</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1819"/>
        <source>The interface language could not be stored: %1</source>
        <translation>界面语言无法保存：%1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1826"/>
        <source>The session archive could not be written.</source>
        <translation>会话存档无法写入。</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1827"/>
        <source>The session archive could not be written: %1</source>
        <translation>会话存档无法写入：%1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1834"/>
        <source>The application could not restart.</source>
        <translation>应用无法重启。</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1835"/>
        <source>The application could not restart: %1</source>
        <translation>应用无法重启：%1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1837"/>
        <source>Restarting to apply interface language %1</source>
        <translation>正在重启以应用界面语言 %1</translation>
    </message>
    <message>
        <source>&amp;Theme</source>
        <translation>主题(&amp;T)</translation>
    </message>
    <message>
        <source>Theme</source>
        <translation>主题</translation>
    </message>
    <message>
        <source>Theme: %1 / %2</source>
        <translation>主题：%1 / %2</translation>
    </message>
    <message>
        <source>Theme &apos;%1&apos; could not be applied: %2</source>
        <translation>主题“%1”无法应用：%2</translation>
    </message>
    <message>
        <source>Ignoring unknown interface theme &apos;%1&apos; (from %2)</source>
        <translation>忽略未知的界面主题“%1”（来自 %2）</translation>
    </message>
    <message>
        <source>Interface theme &apos;%1&apos; was applied but not stored: no settings store is available.</source>
        <translation>界面主题“%1”已应用但未保存：当前没有可用的设置存储。</translation>
    </message>
    <message>
        <source>Interface theme &apos;%1&apos; was applied but could not be stored.</source>
        <translation>界面主题“%1”已应用但无法保存。</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="797"/>
        <source>&amp;Mixed Split Layout</source>
        <translation>混合分屏布局(&amp;M)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="845"/>
        <source>&amp;Outline</source>
        <translation>大纲(&amp;O)</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1045"/>
        <source>About VEdit</source>
        <translation>关于 VEdit</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1612"/>
        <source>Development build</source>
        <translation>开发版</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1613"/>
        <source>Version %1</source>
        <translation>版本 %1</translation>
    </message>
    <message>
        <location filename="../src/app/app_shell.cpp" line="1614"/>
        <source>&lt;h3&gt;VEdit&lt;/h3&gt;&lt;p&gt;%1&lt;/p&gt;&lt;p&gt;A code editor for hardware description languages, with an integrated language-server and lint toolchain, a project model, source control and offline HDL toolchains.&lt;/p&gt;&lt;p&gt;License: MIT. Qt and KDE Frameworks are used under their own licenses.&lt;/p&gt;&lt;p&gt;Homepage: &lt;a href="https://github.com/HaroldZ32/VEdit"&gt;https://github.com/HaroldZ32/VEdit&lt;/a&gt;&lt;br/&gt;Documentation: &lt;a href="https://github.com/HaroldZ32/VEdit/blob/main/docs/USER_GUIDE.md"&gt;USER_GUIDE.md&lt;/a&gt; (or Help &amp;rarr; User Manual, F1)&lt;/p&gt;</source>
        <translation>&lt;h3&gt;VEdit&lt;/h3&gt;&lt;p&gt;%1&lt;/p&gt;&lt;p&gt;面向硬件描述语言的代码编辑器，内置语言服务器与 Lint 工具链、工程模型、源码控制以及离线 HDL 工具链。&lt;/p&gt;&lt;p&gt;许可证：MIT。Qt 与 KDE Frameworks 依其各自许可证使用。&lt;/p&gt;&lt;p&gt;主页：&lt;a href="https://github.com/HaroldZ32/VEdit"&gt;https://github.com/HaroldZ32/VEdit&lt;/a&gt;&lt;br/&gt;文档：&lt;a href="https://github.com/HaroldZ32/VEdit/blob/main/docs/USER_GUIDE.md"&gt;USER_GUIDE.md&lt;/a&gt;（或 帮助 &amp;rarr; 用户手册，F1）&lt;/p&gt;</translation>
    </message>
</context>
<context>
    <name>vedit::app::HelpViewer</name>
    <message>
        <location filename="../src/app/help_viewer.cpp" line="32"/>
        <source>VEdit User Manual</source>
        <translation>VEdit 用户手册</translation>
    </message>
    <message>
        <location filename="../src/app/help_viewer.cpp" line="71"/>
        <source>User Manual</source>
        <translation>用户手册</translation>
    </message>
</context>
<context>
    <name>vedit::editor::FindReplaceBar</name>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="380"/>
        <source>Find</source>
        <translation>查找</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="386"/>
        <source>Case sensitive</source>
        <translation>区分大小写</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="389"/>
        <source>Whole words</source>
        <translation>全词匹配</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="391"/>
        <source>Regular expression</source>
        <translation>正则表达式</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="397"/>
        <source>Current File</source>
        <translation>当前文件</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="399"/>
        <source>Whole Project</source>
        <translation>整个工程</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="401"/>
        <source>Search this document, or hand the query to the Search panel</source>
        <translation>搜索本文档，或将查询交给搜索面板</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="404"/>
        <source>Search and replace only inside the selection</source>
        <translation>仅在选区内搜索和替换</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="413"/>
        <source>Prev</source>
        <translation>上一个</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="414"/>
        <source>Previous match (Shift+F3)</source>
        <translation>上一个匹配 (Shift+F3)</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="417"/>
        <source>Next</source>
        <translation>下一个</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="418"/>
        <source>Next match (F3)</source>
        <translation>下一个匹配 (F3)</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="430"/>
        <source>Close (Esc)</source>
        <translation>关闭 (Esc)</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="441"/>
        <source>Replace with</source>
        <translation>替换为</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="445"/>
        <source>Replace</source>
        <translation>替换</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="446"/>
        <source>Replace the current match</source>
        <translation>替换当前匹配</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="449"/>
        <source>Replace All</source>
        <translation>全部替换</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="450"/>
        <source>Replace every match in one undo step</source>
        <translation>在一次撤销中替换全部匹配</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="762"/>
        <source>Select text to scope the search</source>
        <translation>选中文本以限定搜索范围</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="914"/>
        <location filename="../src/editor/kernel/find_replace.cpp" line="961"/>
        <source>Project replace runs from the Search panel</source>
        <translation>整个工程的替换在搜索面板中执行</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="950"/>
        <source>Replaced 1 match</source>
        <translation>已替换 1 个匹配</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="980"/>
        <source>Replaced %1 of %2 matches</source>
        <translation>已替换 %2 个匹配中的 %1 个</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="999"/>
        <source>Whole project → Search panel</source>
        <translation>整个工程 → 搜索面板</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="1003"/>
        <source>Type to search</source>
        <translation>输入以搜索</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="1008"/>
        <source>No matches</source>
        <translation>无匹配</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="1010"/>
        <source>%1 / %2</source>
        <translation>%1 / %2</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="1012"/>
        <source>%1 matches</source>
        <translation>%1 个匹配</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="1015"/>
        <source> in selection</source>
        <translation> （选区内）</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="1137"/>
        <source>Type a query to search the project</source>
        <translation>输入查询以搜索整个工程</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="1448"/>
        <source>Whole project query sent to the Search panel</source>
        <translation>已将整个工程的查询发送到搜索面板</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="1147"/>
        <source>Whole project: open the Search panel to search the project</source>
        <translation>整个工程：打开搜索面板以搜索整个工程</translation>
    </message>
    <message>
        <location filename="../src/editor/kernel/find_replace.cpp" line="865"/>
        <source>Reset position</source>
        <translation>重置位置</translation>
    </message>
</context>
<context>
    <name>vedit::workspace::FileTreeWidget</name>
    <message>
        <source>Expand All</source>
        <translation>全部展开</translation>
    </message>
    <message>
        <source>Collapse All</source>
        <translation>全部折叠</translation>
    </message>
    <message>
        <source>Expand Folder</source>
        <translation>展开文件夹</translation>
    </message>
    <message>
        <source>Open File</source>
        <translation>打开文件</translation>
    </message>
    <message>
        <source>Copy Path</source>
        <translation>复制路径</translation>
    </message>
    <message>
        <source>Compare With…</source>
        <translation>比较对象…</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="476"/>
        <source>Open Folder</source>
        <translation>打开文件夹</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="493"/>
        <source>New File</source>
        <translation>新建文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="493"/>
        <source>File name:</source>
        <translation>文件名：</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="512"/>
        <source>New Folder</source>
        <translation>新建文件夹</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="512"/>
        <source>Folder name:</source>
        <translation>文件夹名：</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="531"/>
        <source>Rename</source>
        <translation>重命名</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="531"/>
        <source>New name:</source>
        <translation>新名称：</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="555"/>
        <source>Delete the folder &apos;%1&apos; and everything inside it?</source>
        <translation>删除文件夹“%1”及其中的所有内容？</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="557"/>
        <source>Delete the file &apos;%1&apos;?</source>
        <translation>删除文件“%1”？</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="558"/>
        <source>Delete</source>
        <translation>删除</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="654"/>
        <source>This folder is empty.</source>
        <translation>此文件夹为空。</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="658"/>
        <source>No folder open.
Right-click here or choose File → Open Folder.</source>
        <translation>未打开文件夹。
在此处点击右键，或选择“文件 → 打开文件夹”。</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="663"/>
        <source>The folder does not exist: &apos;%1&apos;</source>
        <translation>文件夹不存在：“%1”</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="669"/>
        <source>Cannot read folder &apos;%1&apos;: permission denied.</source>
        <translation>无法读取文件夹“%1”：权限被拒绝。</translation>
    </message>
    <message>
        <location filename="../src/workspace/filetree/file_tree_widget.cpp" line="675"/>
        <source>&apos;%1&apos; is not a folder.</source>
        <translation>“%1”不是文件夹。</translation>
    </message>
</context>
<context>
    <name>vedit::workspace::search::SearchPanel</name>
    <message>
        <source>Open Match</source>
        <translation>打开匹配项</translation>
    </message>
    <message>
        <source>Copy Match</source>
        <translation>复制匹配项</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="37"/>
        <location filename="../src/workspace/search/search_panel.cpp" line="284"/>
        <location filename="../src/workspace/search/search_panel.cpp" line="560"/>
        <location filename="../src/workspace/search/search_panel.cpp" line="963"/>
        <location filename="../src/workspace/search/search_panel.cpp" line="1222"/>
        <location filename="../src/workspace/search/search_panel.cpp" line="1356"/>
        <source>No project root. Open a project to search its files.</source>
        <translation>无工程根目录。打开工程以搜索其文件。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="92"/>
        <source>Search text in the project…</source>
        <translation>在工程中搜索文本…</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="100"/>
        <source>Match case</source>
        <translation>区分大小写</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="109"/>
        <source>Whole words</source>
        <translation>全词匹配</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="116"/>
        <source>Regular expression (project-wide: RE2 style, no backreferences or lookaround)</source>
        <translation>正则表达式（全工程：RE2 风格，不支持反向引用和环视）</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="125"/>
        <source>Current File</source>
        <translation>当前文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="127"/>
        <source>Whole Project</source>
        <translation>整个工程</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="130"/>
        <source>Search the active document or the whole project</source>
        <translation>搜索当前文档或整个工程</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="137"/>
        <source>Only .v/.vh/.sv/.svh files (explicit extension table)</source>
        <translation>仅 .v/.vh/.sv/.svh 文件（显式扩展名表）</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="140"/>
        <source>Search</source>
        <translation>搜索</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="144"/>
        <source>Cancel</source>
        <translation>取消</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="161"/>
        <source>Replace with</source>
        <translation>替换为</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="163"/>
        <source>Replace</source>
        <translation>替换</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="165"/>
        <source>Replace the current match and advance to the next one</source>
        <translation>替换当前匹配并前进到下一个</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="167"/>
        <location filename="../src/workspace/search/search_panel.cpp" line="1663"/>
        <source>Replace All</source>
        <translation>全部替换</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="169"/>
        <source>Replace every match (asks for confirmation with the file and hit counts first)</source>
        <translation>替换所有匹配（先以文件和命中数请求确认）</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="193"/>
        <source>File</source>
        <translation>文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="193"/>
        <source>Line</source>
        <translation>行</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="193"/>
        <source>Match</source>
        <translation>匹配</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="286"/>
        <location filename="../src/workspace/search/search_panel.cpp" line="564"/>
        <location filename="../src/workspace/search/search_panel.cpp" line="965"/>
        <location filename="../src/workspace/search/search_panel.cpp" line="1226"/>
        <source>Enter a query and press Search.</source>
        <translation>输入查询并按“搜索”。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="421"/>
        <source>A replace is still running, so the Ctrl+F hand-off was not applied. Wait for it to finish and search again.</source>
        <translation>替换仍在进行中，因此未应用 Ctrl+F 交接。请等待其完成后再重新搜索。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="503"/>
        <location filename="../src/workspace/search/search_panel.cpp" line="554"/>
        <source>A replace is still running, so the search was not started. Wait for it to finish and run the search again.</source>
        <translation>替换仍在进行中，因此未启动搜索。请等待其完成后再运行搜索。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="519"/>
        <source>Counting matches…</source>
        <translation>正在统计匹配数…</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="520"/>
        <source>Searching…</source>
        <translation>搜索中…</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="542"/>
        <source>The previous search did not stop in time; try again.</source>
        <translation>上一次搜索未及时停止；请重试。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="571"/>
        <location filename="../src/workspace/search/search_panel.cpp" line="1237"/>
        <source>No current file. Open a document or choose Whole Project.</source>
        <translation>无当前文件。请打开文档或选择“整个工程”。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="582"/>
        <source>Cancelling…</source>
        <translation>正在取消…</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="775"/>
        <source>Replace All refused: the query or options changed while the counting scan was running; nothing was replaced. Run the search and Replace All again.</source>
        <translation>全部替换被拒绝：统计扫描运行期间查询或选项发生变化；未替换任何内容。请重新搜索后再执行全部替换。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="782"/>
        <source>the counting scan was cancelled</source>
        <translation>统计扫描已取消</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="783"/>
        <source>Replace All refused: %1</source>
        <translation>全部替换被拒绝：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="787"/>
        <source>Replace All refused: the result limit (%1) was reached; narrow the query first</source>
        <translation>全部替换被拒绝：已达到结果上限（%1）；请先缩小查询范围</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="797"/>
        <source>Replace All refused: the counting scan stopped at the %1 ms time budget, so the hit list is incomplete; narrow the query first</source>
        <translation>全部替换被拒绝：统计扫描在 %1 ms 时间预算处停止，命中列表不完整；请先缩小查询范围</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="813"/>
        <source>Replace All refused: &quot;%1&quot; was written while the counting scan was running, so the hit positions may be stale; nothing was replaced. Run the search and Replace All again.</source>
        <translation>全部替换被拒绝：“%1”在统计扫描运行期间被写入，命中位置可能已失效；未替换任何内容。请重新搜索后再执行全部替换。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="828"/>
        <source>Search failed: %1</source>
        <translation>搜索失败：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="839"/>
        <source>The query or options changed while the search was running; run the search again.</source>
        <translation>搜索运行期间查询或选项发生变化；请重新搜索。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="847"/>
        <source>Search cancelled before any hit.</source>
        <translation>搜索在任何命中前被取消。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="849"/>
        <source>No results within the %1 ms time budget.</source>
        <translation>在 %1 毫秒时间预算内无结果。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="851"/>
        <source>No results. Nothing matched &quot;%1&quot; in %2.</source>
        <translation>无结果。%2 中没有匹配“%1”的内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="898"/>
        <source>No project root.</source>
        <translation>无工程根目录。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="898"/>
        <source>In %1</source>
        <translation>于 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="952"/>
        <location filename="../src/workspace/search/search_panel.cpp" line="1376"/>
        <source>The query or options changed; run the search again.</source>
        <translation>查询或选项已变化；请重新搜索。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1134"/>
        <source>the result list has no frozen scan identity; run the search again before replacing</source>
        <translation>结果列表没有冻结的扫描标识；替换前请重新搜索</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1139"/>
        <source>the operation has no query, so the ranges cannot be verified; refusing to write without verification</source>
        <translation>该操作没有查询，无法校验范围；未经验证拒绝写入</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1145"/>
        <source>the query is empty, so the ranges cannot be verified; run the search again before replacing</source>
        <translation>查询为空，无法校验范围；替换前请重新搜索</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1150"/>
        <source>the query or match options changed since the scan; run the search again before replacing</source>
        <translation>自扫描以来查询或匹配选项已变化；替换前请重新搜索</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1162"/>
        <source>the search scope or options changed since the scan; run the search again before replacing</source>
        <translation>自扫描以来搜索范围或选项已变化；替换前请重新搜索</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1172"/>
        <source> Nothing was replaced.</source>
        <translation> 未替换任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1174"/>
        <location filename="../src/workspace/search/search_panel.cpp" line="1602"/>
        <source> %1 document(s) were already saved and remain on disk; nothing was replaced.</source>
        <translation> 已保存的 %1 个文档仍保留在磁盘上；未替换任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1201"/>
        <source>the editor bridge is unavailable, so the unsaved buffer state cannot be checked</source>
        <translation>编辑器桥接不可用，无法检查未保存的缓冲区状态</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1211"/>
        <source>&quot;%1&quot;: %2</source>
        <translation>“%1”：%2</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1273"/>
        <source>Replace All refused: the editor bridge is unavailable, so the unsaved-buffer state cannot be checked.</source>
        <translation>全部替换被拒绝：编辑器桥接不可用，无法检查未保存缓冲区状态。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1309"/>
        <source>Replace All refused: an unsaved editor document could not be saved: %1</source>
        <translation>全部替换被拒绝：有未保存的编辑器文档无法保存：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1313"/>
        <source>The %1 document(s) already saved remain on disk; nothing was replaced.</source>
        <translation>已保存的 %1 个文档仍保留在磁盘上；未替换任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1317"/>
        <source>Nothing was replaced.</source>
        <translation>未替换任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1363"/>
        <source>No match to replace; run the search first.</source>
        <translation>没有可替换的匹配；请先运行搜索。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1372"/>
        <source>Replace refused: %1</source>
        <translation>替换被拒绝：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1395"/>
        <source>Replace refused: this row belongs to an older search; run the search again before replacing.</source>
        <translation>替换被拒绝：此行属于较早的搜索；替换前请重新搜索。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1400"/>
        <source>The result list is out of date; run the search again.</source>
        <translation>结果列表已过期；请重新搜索。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1405"/>
        <source>Replace refused: this match reports no replaceable range.</source>
        <translation>替换被拒绝：此匹配没有报告可替换范围。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1423"/>
        <source>Replace refused: &quot;%1&quot; is not covered by the frozen scan snapshot; nothing was written (run the search again).</source>
        <translation>替换被拒绝：“%1”不在冻结的扫描快照范围内；未写入任何内容（请重新搜索）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1436"/>
        <source>Replace refused: &quot;%1&quot; was written while the search was running, so this match may have moved; nothing was written. Run the search again.</source>
        <translation>替换被拒绝：“%1”在搜索运行期间被写入，此匹配可能已移动；未写入任何内容。请重新搜索。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1458"/>
        <source>Replace refused: &quot;%1&quot; changed after the search; nothing was written. Run the search again.</source>
        <translation>替换被拒绝：“%1”在搜索之后发生变化；未写入任何内容。请重新搜索。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1480"/>
        <source>Replace refused: the unsaved edits in &quot;%1&quot; moved line %2, so this match is no longer where the search found it; the document was not saved and nothing was replaced. Save it and run the search again.</source>
        <translation>替换被拒绝：“%1”中未保存的编辑移动了第 %2 行，此匹配已不在搜索找到的位置；该文档未保存，也未替换任何内容。请保存后重新搜索。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1511"/>
        <source>Replace refused: the unsaved edits in &quot;%1&quot; cannot be checked against line %2 (the editor did not provide the buffer text), and that line is longer than the 400-character search preview, so the match cannot be re-identified; nothing was replaced. Save the document and run the search again.</source>
        <translation>替换被拒绝：“%1” 中的未保存修改无法与第 %2 行核对（编辑器未提供缓冲区文本），且该行长度超过 400 字符的搜索预览，无法重新定位匹配项；未替换任何内容。请保存文档后重新搜索。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1518"/>
        <source>Replace refused: the unsaved edits in &quot;%1&quot; changed where line %2 sits in the buffer, and that line is longer than the 400-character search preview, so the match cannot be re-identified from the preview alone; the document was not saved and nothing was replaced. Save it and run the search again.</source>
        <translation>替换被拒绝：“%1” 中的未保存修改改变了第 %2 行在缓冲区中的位置，且该行长度超过 400 字符的搜索预览，仅凭预览无法重新定位匹配项；文档未保存，也未替换任何内容。请保存后重新搜索。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1538"/>
        <source>Replace refused: &quot;%1&quot; has unsaved changes that could not be saved: %2</source>
        <translation>替换被拒绝：“%1”有无法保存的未保存更改：%2</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1572"/>
        <source>Replace All: no match to replace.</source>
        <translation>全部替换：没有可替换的匹配。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1595"/>
        <source>Replace All cancelled;</source>
        <translation>全部替换已取消；</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1597"/>
        <source> nothing was written.</source>
        <translation>未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1629"/>
        <source>the query or options changed while the confirmation was open</source>
        <translation>确认对话框打开期间查询或选项发生变化</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1632"/>
        <source>Replace All refused: %1; nothing was replaced. Run the search and Replace All again.</source>
        <translation>全部替换被拒绝：%1；未替换任何内容。请重新搜索后再执行全部替换。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1647"/>
        <source>Replace &quot;%1&quot; with &quot;%2&quot;?

%3 occurrence(s) in %4 file(s) will be replaced.</source>
        <translation>将“%1”替换为“%2”？

将替换 %4 个文件中的 %3 处。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1659"/>
        <source>

%1 affected unsaved editor document(s) were saved first: %2</source>
        <translation>

已先保存 %1 个受影响的未保存编辑器文档：%2</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1678"/>
        <source>Replace refused: the operation has no query, so the ranges cannot be verified; nothing was written.</source>
        <translation>替换被拒绝：该操作没有查询，无法校验范围；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1691"/>
        <source>Replace refused: %1; nothing was written. Run the search again.</source>
        <translation>替换被拒绝：%1；未写入任何内容。请重新搜索。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1704"/>
        <source>Replace refused: a hit does not belong to the scan being replaced; nothing was written.</source>
        <translation>替换被拒绝：有命中不属于正在替换的扫描；未写入任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1721"/>
        <source>Replace is unavailable: this build does not link the atomic save path.</source>
        <translation>替换不可用：此构建未链接原子保存路径。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1734"/>
        <source>Replacing…</source>
        <translation>正在替换…</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1735"/>
        <source>Replacing %1 occurrence(s)…</source>
        <translation>正在替换 %1 处…</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1782"/>
        <source>Replaced %1 occurrence(s) in %2 file(s).</source>
        <translation>已替换 %2 个文件中的 %1 处。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1787"/>
        <source>%1 file(s) skipped (not valid UTF-8 or unreadable).</source>
        <translation>已跳过 %1 个文件（非有效 UTF-8 或无法读取）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1792"/>
        <source>Replace cancelled; %1 occurrence(s) in %2 file(s) were written.</source>
        <translation>替换已取消；已写入 %2 个文件中的 %1 处。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1798"/>
        <source>Replace failed after writing %1 occurrence(s) in %2 file(s): %3</source>
        <translation>在写入 %2 个文件中的 %1 处之后替换失败：%3</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1803"/>
        <source>Replace failed: %1</source>
        <translation>替换失败：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1813"/>
        <source>%1 file(s) changed during replace — not reloaded: %2</source>
        <translation>%1 个文件在替换期间发生变化——未重新加载：%2</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1827"/>
        <source>Search failed.</source>
        <translation>搜索失败。</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1830"/>
        <source>%1 hits in %2 of %3 files — %4 ms</source>
        <translation>%3 个文件中的 %2 个里有 %1 个命中 — %4 毫秒</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1836"/>
        <source>Cancelled: </source>
        <translation>已取消：</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1841"/>
        <source>result limit %1 reached</source>
        <translation>达到结果上限 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1844"/>
        <source>time budget %1 ms reached</source>
        <translation>达到时间预算 %1 毫秒</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1847"/>
        <source>%1 too large skipped</source>
        <translation>跳过 %1 个过大文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1850"/>
        <source>%1 binary skipped</source>
        <translation>跳过 %1 个二进制文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/search/search_panel.cpp" line="1853"/>
        <source>%1 unreadable skipped</source>
        <translation>跳过 %1 个不可读文件</translation>
    </message>
</context>
<context>
    <name>vedit::workspace::settings::SettingsPanel</name>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="313"/>
        <source>Theme</source>
        <translation>主题</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="317"/>
        <source>Theme:</source>
        <translation>主题：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="319"/>
        <source>Applied immediately and stored as `theme` by the Rust service.</source>
        <translation>立即生效，由 Rust 服务以 `theme` 存储。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="325"/>
        <source>Shortcuts</source>
        <translation>快捷键</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="326"/>
        <source>Tools</source>
        <translation>工具</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="334"/>
        <source>Command shortcuts; a conflicting binding is shown in red.</source>
        <translation>命令快捷键；冲突的绑定以红色显示。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="335"/>
        <source>LSP backend, lint engine, tool paths and -I/-D.</source>
        <translation>LSP 后端、lint 引擎、工具路径与 -I/-D。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="346"/>
        <source>Diagnostics</source>
        <translation>诊断</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="359"/>
        <source>Reload from disk</source>
        <translation>从磁盘重新加载</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="545"/>
        <source>Auto</source>
        <translation>自动</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="550"/>
        <source>Interface language. Auto follows the system locale; a switch needs a restart.</source>
        <translation>界面语言。自动跟随系统区域设置；切换需要重启。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="551"/>
        <source>Restart now to apply</source>
        <translation>立即重启以应用</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="558"/>
        <source>Interface language:</source>
        <translation>界面语言：</translation>
    </message>
    <message>
        <source>Host shell:</source>
        <translation>宿主 Shell：</translation>
    </message>
    <message>
        <source>Used by new terminal sessions and Git and SVN jobs.</source>
        <translation>供新终端会话及 Git 和 SVN 任务使用。</translation>
    </message>
    <message>
        <source>%1 (unavailable)</source>
        <translation>%1（不可用）</translation>
    </message>
    <message>
        <source>The host shell preference could not be confirmed. Reload settings and try again.</source>
        <translation>无法确认宿主 Shell 设置。请重新加载设置后再试。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="559"/>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1304"/>
        <source>The interface language is applied on the next start.</source>
        <translation>界面语言在下次启动时生效。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1302"/>
        <source>Restart to apply.</source>
        <translation>重启后生效。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="574"/>
        <source>Which language server answers diagnostics, outline, definition, references and rename.</source>
        <translation>由哪个语言服务器提供诊断、大纲、定义、引用与重命名。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="327"/>
        <source>FIM</source>
        <translation>FIM</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="331"/>
        <source>Appearance</source>
        <translation>外观</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="332"/>
        <source>Lint</source>
        <translation>Lint</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="333"/>
        <source>Format</source>
        <translation>格式化</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="337"/>
        <source>Fill-in completions. The API key is never stored in settings.toml.</source>
        <translation>填充补全。API 密钥从不写入 settings.toml。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="339"/>
        <source>Application font (applied immediately) and interface scale (applied on the next start).</source>
        <translation>应用字体（立即生效）与界面缩放（下次启动生效）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="342"/>
        <source>The selected lint engine&apos;s options. Both engines keep their own settings.</source>
        <translation>所选 Lint 引擎的选项。两个引擎各自保存自己的设置。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="344"/>
        <source>verible-verilog-format options; an empty value passes no flag.</source>
        <translation>verible-verilog-format 的选项；留空则不传任何标志。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="429"/>
        <source>Type the API key first; the field is write-only.</source>
        <translation>请先输入 API 密钥；该字段为只写。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="434"/>
        <source>API key stored owner-only (0600) in %1</source>
        <translation>API 密钥已以仅所有者可读 (0600) 存储在 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="501"/>
        <source>Command</source>
        <translation>命令</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="501"/>
        <source>State</source>
        <translation>状态</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="512"/>
        <source>Assign to selected command</source>
        <translation>分配给所选命令</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="518"/>
        <source>New shortcut:</source>
        <translation>新快捷键：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="576"/>
        <source>LSP backend:</source>
        <translation>LSP 后端：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="585"/>
        <source>Which tool runs the project-wide batch lint (independent of the LSP backend).</source>
        <translation>由哪个工具执行工程级批量 lint（与 LSP 后端无关）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="586"/>
        <source>Lint engine:</source>
        <translation>lint 引擎：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="589"/>
        <source>verible-verilog-ls:</source>
        <translation>verible-verilog-ls：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="593"/>
        <source>slang:</source>
        <translation>slang：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="597"/>
        <source>slang-server:</source>
        <translation>slang-server：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="601"/>
        <source>verible-verilog-format:</source>
        <translation>verible-verilog-format：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="606"/>
        <source>verible rules:</source>
        <translation>verible 规则：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="612"/>
        <source>one directory per line, e.g. rtl/include</source>
        <translation>每行一个目录，例如 rtl/include</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="614"/>
        <source>Include dirs (-I):</source>
        <translation>包含目录 (-I)：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="618"/>
        <source>one define per line, e.g. WIDTH=8</source>
        <translation>每行一个宏定义，例如 WIDTH=8</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="620"/>
        <source>Defines (-D):</source>
        <translation>宏定义 (-D)：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="623"/>
        <source>Stored in settings.toml. A saved change is applied live — the running app reads the file within about 300 ms, no restart needed: the realtime LSP session restarts with the selected backend, and the lint engine applies to the next Lint Project run. -I/-D are handed to the project-wide lint.</source>
        <translation>存储在 settings.toml。保存后的改动无需重启即会生效——运行中的程序约 300 ms 内读入：实时 LSP 会话用选中的后端重启，lint 引擎在下次 Lint Project 时生效。-I/-D 交给工程级 lint。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="642"/>
        <source>Enable FIM completion</source>
        <translation>启用 FIM 补全</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="646"/>
        <source>Show the suggestion as ghost text in the editor</source>
        <translation>在编辑器中将建议显示为幽灵文本</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="807"/>
        <source>Provider:</source>
        <translation>服务商：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="802"/>
        <source>Custom</source>
        <translation>自定义</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="803"/>
        <source>DeepSeek</source>
        <translation>DeepSeek</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="804"/>
        <source>OpenAI</source>
        <translation>OpenAI</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="805"/>
        <source>Ollama</source>
        <translation>Ollama</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="806"/>
        <source>llama.cpp</source>
        <translation>llama.cpp</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="657"/>
        <source>Protocol:</source>
        <translation>协议：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="662"/>
        <source>Endpoint:</source>
        <translation>端点：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="666"/>
        <source>model name (required for the OpenAI protocol)</source>
        <translation>模型名称（OpenAI 协议必填）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="667"/>
        <source>Model:</source>
        <translation>模型：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="675"/>
        <source>Timeout:</source>
        <translation>超时：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="681"/>
        <source>Max tokens:</source>
        <translation>最大 token 数：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="854"/>
        <source>Detect</source>
        <translation>检测</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="857"/>
        <source>Check the endpoint and authentication, and list its models. Sends GET only.</source>
        <translation>检查端点与鉴权，并列出可用模型。只发送 GET 请求。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1767"/>
        <source>Detecting…</source>
        <translation>正在检测…</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1863"/>
        <source>Detect succeeded: %1, %2 models (%3 ms)</source>
        <translation>检测成功：%1，%2 个模型（%3 ms）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1797"/>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1804"/>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1813"/>
        <source>Detect failed: %1</source>
        <translation>检测失败：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1797"/>
        <source>invalid request parameters</source>
        <translation>请求参数无效</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1804"/>
        <source>unreadable probe response</source>
        <translation>检测响应无法解析</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1813"/>
        <source>unknown reason</source>
        <translation>未知原因</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="685"/>
        <source>API key</source>
        <translation>API 密钥</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="690"/>
        <source>write-only — the stored key is never shown</source>
        <translation>只写 — 已存储的密钥永不显示</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="696"/>
        <source>Save key</source>
        <translation>保存密钥</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="698"/>
        <source>Remove key file</source>
        <translation>删除密钥文件</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="711"/>
        <source>The key is never written to settings.toml and never logged. VEDIT_FIM_API_KEY takes priority; otherwise it is read from the owner-only (0600) file `fim_api_key` beside settings.toml.</source>
        <translation>密钥永不写入 settings.toml，也不记录日志。VEDIT_FIM_API_KEY 优先；否则读取 settings.toml 旁边仅所有者可读 (0600) 的 `fim_api_key` 文件。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="720"/>
        <source>FIM is off by default. After enabling and applying provider settings, press %1 or choose Request FIM Completion in the editor menu. Each request sends the current document, split at the caret, to the configured endpoint. Tab inserts the suggestion, and Esc dismisses it.</source>
        <translation>FIM 默认关闭。启用并应用服务商设置后，按 %1 或在编辑器菜单中选择“请求 FIM 补全”。每次请求会以光标为分界，将当前文档发送到所配置的端点。Tab 插入建议，Esc 取消。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1312"/>
        <source>The settings store is unavailable.</source>
        <translation>设置存储不可用。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1333"/>
        <source>The settings store did not answer.</source>
        <translation>设置存储未响应。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1339"/>
        <source>The settings store refused the write.</source>
        <translation>设置存储拒绝了写入。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1354"/>
        <source>The interface language is already the stored one.</source>
        <translation>界面语言已是当前保存的值。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1367"/>
        <source>Restarting to apply the interface language…</source>
        <translation>正在重启以应用界面语言…</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1372"/>
        <source>Language not switched: restart cancelled</source>
        <translation>语言未切换：重启已取消</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1376"/>
        <source>The interface language could not be changed.</source>
        <translation>界面语言未能更改。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1492"/>
        <source>settings.toml held a plaintext `fim.api_key`; it is ignored and will be removed on the next save — use %1 or the owner-only key file instead.</source>
        <translation>settings.toml 中曾以明文保存 `fim.api_key`；它已被忽略，并将在下次保存时移除 — 请改用 %1 或仅所有者可读的密钥文件。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1534"/>
        <source>Key source: environment variable %1 — it takes priority and is never written to disk.</source>
        <translation>密钥来源：环境变量 %1 — 它优先且永不写入磁盘。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1540"/>
        <source>Key source: owner-only key file (0600) %1</source>
        <translation>密钥来源：仅所有者可读的密钥文件 (0600) %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1544"/>
        <source>Key source: %1 is readable by other users, so it is IGNORED. Run `chmod 600` on it, or use %2.</source>
        <translation>密钥来源：%1 可被其他用户读取，因此被忽略。请对其运行 `chmod 600`，或使用 %2。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1550"/>
        <source>Key source: none — set %1 or save a key here.</source>
        <translation>密钥来源：无 — 请设置 %1 或在此保存密钥。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1580"/>
        <source>cannot create the settings directory %1; the API key was NOT stored</source>
        <translation>无法创建设置目录 %1；API 密钥未存储</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1589"/>
        <source>cannot write the API key file %1: %2; the API key was NOT stored</source>
        <translation>无法写入 API 密钥文件 %1：%2；API 密钥未存储</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1601"/>
        <source>the API key is empty; nothing was stored</source>
        <translation>API 密钥为空；未存储任何内容</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1612"/>
        <source>cannot remove the API key file %1</source>
        <translation>无法删除 API 密钥文件 %1</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1623"/>
        <source>The owner-only key file was removed; %1 is still set and still wins.</source>
        <translation>仅所有者可读的密钥文件已删除；%1 仍被设置且仍然优先。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1626"/>
        <source>The API key file was removed; FIM has no key.</source>
        <translation>API 密钥文件已删除；FIM 没有密钥。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1882"/>
        <source>Interface</source>
        <translation>界面</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1889"/>
        <source>Follow the system</source>
        <translation>跟随系统</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1891"/>
        <source>ui.font_point_size: application font size in points. Applied immediately; &quot;Follow the system&quot; stores no value at all.</source>
        <translation>ui.font_point_size：应用字体大小（磅）。立即生效；选择「跟随系统」时不保存任何值。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1893"/>
        <source>Font size:</source>
        <translation>字体大小：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1901"/>
        <source>ui.scale_percent: interface zoom. Qt reads QT_SCALE_FACTOR once, when the application is constructed, so this takes effect on the next start.</source>
        <translation>ui.scale_percent：界面缩放。Qt 只在应用构造时读取一次 QT_SCALE_FACTOR，因此下次启动才生效。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1903"/>
        <source>Interface scale:</source>
        <translation>界面缩放：</translation>
    </message>
    <message>
        <source>Code editor</source>
        <translation>代码编辑器</translation>
    </message>
    <message>
        <source>Editor default</source>
        <translation>编辑器默认</translation>
    </message>
    <message>
        <source>Font family:</source>
        <translation>字体：</translation>
    </message>
    <message>
        <source>Size (pt):</source>
        <translation>字号（磅）：</translation>
    </message>
    <message>
        <source>The code font preference could not be saved.</source>
        <translation>无法保存代码字体设置。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1930"/>
        <source>The options of the selected lint engine (Tools → Lint engine). The page shows one set of controls; both engines keep their own settings, so switching the engine never loses the other one.</source>
        <translation>所选 Lint 引擎的选项（工具 → Lint 引擎）。本页只有一套控件；两个引擎各自保存自己的设置，切换引擎不会丢失另一套。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1937"/>
        <source>verible-verilog-lint</source>
        <translation>verible-verilog-lint</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1949"/>
        <source>No flag (verible default)</source>
        <translation>不传标志（verible 默认）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1953"/>
        <source>Rule set (--ruleset):</source>
        <translation>规则集（--ruleset）：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1957"/>
        <source>empty: verible&apos;s built-in rule set</source>
        <translation>空：使用 verible 内置规则集</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1958"/>
        <source>Rules (--rules):</source>
        <translation>规则（--rules）：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1961"/>
        <source>Rules file (--rules_config):</source>
        <translation>规则文件（--rules_config）：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1968"/>
        <source>empty: no waiver files (one path per line)</source>
        <translation>空：不使用豁免文件（每行一个路径）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1970"/>
        <source>Waiver files (--waiver_files):</source>
        <translation>豁免文件（--waiver_files）：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1974"/>
        <source>No flag (verible default: no)</source>
        <translation>不传标志（verible 默认：否）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1980"/>
        <source>Autofix (--autofix):</source>
        <translation>自动修复（--autofix）：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1983"/>
        <source>slang</source>
        <translation>slang</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1994"/>
        <source>empty: slang&apos;s own selection (one -W value per line, e.g. everything)</source>
        <translation>空：使用 slang 自身的选择（每行一个 -W 值，例如 everything）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1996"/>
        <source>Warnings (-W):</source>
        <translation>警告（-W）：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2000"/>
        <source>empty: slang&apos;s own limit</source>
        <translation>空：使用 slang 自身的上限</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2002"/>
        <source>Error limit (--error-limit):</source>
        <translation>错误上限（--error-limit）：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2030"/>
        <source>Options for verible-verilog-format. An empty value means &quot;use the formatter&apos;s own default&quot;: no flag is passed at all, so an untouched page formats exactly as before.</source>
        <translation>verible-verilog-format 的选项。留空表示「使用格式化器自身的默认值」：完全不传标志，未改动的页面与以前完全一致。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2037"/>
        <source>Formatting</source>
        <translation>格式化选项</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2057"/>
        <source>Advanced options</source>
        <translation>高级选项</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2083"/>
        <source>Restore defaults</source>
        <translation>恢复默认</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2086"/>
        <source>Clears every format option, so the formatter&apos;s own defaults apply and no flag is passed.</source>
        <translation>清空所有格式化选项，改用格式化器自身的默认值，不传任何标志。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2136"/>
        <source>Scale 100 %: no QT_SCALE_FACTOR override is set.</source>
        <translation>缩放 100%：不设置 QT_SCALE_FACTOR。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2137"/>
        <source>Scale %1 %: the next start sets QT_SCALE_FACTOR=%2 — restart VEdit to apply it.</source>
        <translation>缩放 %1%：下次启动将设置 QT_SCALE_FACTOR=%2 —— 重启 VEdit 生效。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2217"/>
        <source>verible-verilog-lint (selected)</source>
        <translation>verible-verilog-lint（已选中）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2218"/>
        <source>verible-verilog-lint (not the selected engine)</source>
        <translation>verible-verilog-lint（非当前引擎）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2222"/>
        <source>slang (selected)</source>
        <translation>slang（已选中）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2223"/>
        <source>slang (not the selected engine)</source>
        <translation>slang（非当前引擎）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2297"/>
        <source>%1 is sent to the selected lint job.</source>
        <translation>会向所选 Lint 任务发送 %1。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2313"/>
        <source>Active engine. -W and --error-limit are applied to the lint job.</source>
        <translation>当前引擎。-W 与 --error-limit 会应用到 Lint 任务。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2307"/>
        <source>Not the selected engine — these controls are disabled. Switch Tools → Lint engine to verible-verilog-lint to edit them; their values are kept.</source>
        <translation>不是当前引擎——这些控件已禁用。切换到 工具 → Lint 引擎 → verible-verilog-lint 即可编辑；它们的值会保留。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2314"/>
        <source>Not the selected engine — these controls are disabled. Switch Tools → Lint engine to slang to edit them; their values are kept.</source>
        <translation>不是当前引擎——这些控件已禁用。切换到 工具 → Lint 引擎 → slang 即可编辑；它们的值会保留。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2322"/>
        <source>Every option of the selected engine is applied to the lint job.</source>
        <translation>所选引擎的全部选项都会应用到 Lint 任务。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2387"/>
        <source>Format options restored to verible&apos;s defaults (no flags are passed).</source>
        <translation>格式化选项已恢复为 verible 默认值（不传任何标志）。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="501"/>
        <source>Effective shortcut</source>
        <translation>生效快捷键</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="501"/>
        <source>Default</source>
        <translation>默认</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="909"/>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="919"/>
        <source>(unbound)</source>
        <translation>（未绑定）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="925"/>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="928"/>
        <source>(none)</source>
        <translation>（无）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="937"/>
        <source>custom</source>
        <translation>自定义</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="940"/>
        <source>unbound</source>
        <translation>未绑定</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="942"/>
        <source>default</source>
        <translation>默认</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="514"/>
        <source>Reset to Default</source>
        <translation>恢复默认</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="516"/>
        <source>Reset All to Defaults</source>
        <translation>全部恢复默认</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="965"/>
        <source>Every shortcut is back to its default.</source>
        <translation>所有快捷键已恢复默认。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="870"/>
        <source>Shortcut %1 is already used by %2 — nothing was changed.</source>
        <translation>快捷键 %1 已被 %2 占用，未做任何更改。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="860"/>
        <source>%1 (%2)</source>
        <translation>%1（%2）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="1731"/>
        <source>%1: %2 also used by the editor (%3)</source>
        <translation>%1：%2 也被编辑器使用（%3）</translation>
    </message>
    <message>
        <source>Interface theme:</source>
        <translation>界面主题：</translation>
    </message>
    <message>
        <source>Applied immediately and stored as `uiTheme` by the Rust service.</source>
        <translation>立即生效，由 Rust 服务以 `uiTheme` 存储。</translation>
    </message>
    <message>
        <source>Interface theme &apos;%1&apos; could not be applied.</source>
        <translation>界面主题“%1”无法应用。</translation>
    </message>
    <message>
        <source>Interface theme &apos;%1&apos; could not be applied: %2</source>
        <translation>界面主题“%1”无法应用：%2</translation>
    </message>
    <message>
        <source>Interface theme &apos;%1&apos; applied and stored by the Rust service.</source>
        <translation>界面主题“%1”已应用并由 Rust 服务保存。</translation>
    </message>
    <message>
        <source>Ignoring unknown interface theme &apos;%1&apos; (from %2)</source>
        <translation>忽略未知的界面主题“%1”（来自 %2）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2394"/>
        <source>Active engine. --ruleset, --rules, --rules_config, --waiver_files and --autofix are applied to the lint job; a stored --autofix value is sent verbatim. patch-interactive and inplace-interactive need a terminal this product does not have, so they are offered as unavailable with that reason.</source>
        <translation>当前引擎。--ruleset、--rules、--rules_config、--waiver_files 与 --autofix 都会应用到 Lint 任务；已存储的 --autofix 值会原样发送。patch-interactive 与 inplace-interactive 需要本产品没有的终端，因此以该原因标记为不可用。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_panel.cpp" line="2421"/>
        <source>This build cannot send %1 to the lint job yet (the C ABI has no field for them); the control is disabled with this reason, and the value is kept so nothing is silently rewritten.</source>
        <translation>此构建尚无法把 %1 发送给 Lint 任务（C ABI 没有对应字段）；该控件因此被禁用，值会保留，不会静默改写任何内容。</translation>
    </message>
</context>
<context>
    <name>product_theme</name>
    <message>
        <source>Cloud White</source>
        <translation>云雾白</translation>
    </message>
    <message>
        <source>Warm Apricot</source>
        <translation>暖杏黄</translation>
    </message>
    <message>
        <source>Mint Green</source>
        <translation>薄荷绿</translation>
    </message>
    <message>
        <source>Sky Blue</source>
        <translation>晴空蓝</translation>
    </message>
    <message>
        <source>Obsidian</source>
        <translation>曜石黑</translation>
    </message>
    <message>
        <source>Deep Navy</source>
        <translation>深夜蓝</translation>
    </message>
</context>
<context>
    <name>vedit::workspace::settings::EnvImportPage</name>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="825"/>
        <source> %1 secret-shaped row(s) were skipped: they stay masked until you reveal them explicitly.</source>
        <translation> 已跳过 %1 个形似机密的行：在你显式显示它们之前，它们保持遮盖。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1096"/>
        <source> · stderr tail: %1</source>
        <translation> · stderr 尾部：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="820"/>
        <source>%1 checked variable(s) staged for the %2 layer — press OK or Apply to store them.</source>
        <translation>已把 %1 个勾选的变量暂存到%2层 — 按“确定”或“应用”存储。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1048"/>
        <source>%1 imported variable(s) read from %2.</source>
        <translation>已从 %2 读取 %1 个导入变量。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1213"/>
        <source>%1 problem(s): %2</source>
        <translation>%1 个问题：%2</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="854"/>
        <source>%1 stored variable(s) removed from the draft — press OK or Apply to store the result.</source>
        <translation>已从草稿中移除 %1 个已存储变量 — 按“确定”或“应用”存储结果。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1109"/>
        <source>%1 variable(s) were added or changed; none is selected.</source>
        <translation>有 %1 个变量被新增或修改；未选中任何变量。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="270"/>
        <source>(no rc file: only the shell's own environment)</source>
        <translation>（无 rc 文件：只读取 Shell 自身的环境）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="596"/>
        <source>(not set)</source>
        <translation>（未设置）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="262"/>
        <source>(the shell family's default program)</source>
        <translation>（该 Shell 家族的默认程序）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1090"/>
        <source>(unknown)</source>
        <translation>（未知）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="493"/>
        <source>A request is already in flight; wait for it to finish.</source>
        <translation>已有请求在处理中；请等待它完成。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="599"/>
        <source>A secret-shaped name is masked until you reveal it; the value is stored as captured when you check it while revealed.</source>
        <translation>形似机密的名称会被遮盖，直到你显示它；在已显示状态下勾选时，值会按捕获到的样子存储。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="872"/>
        <source>A variable name must not contain '='.</source>
        <translation>变量名不得包含 '='。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="877"/>
        <source>A variable name must not contain control characters.</source>
        <translation>变量名不得包含控制字符。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="400"/>
        <source>Add / update</source>
        <translation>添加 / 更新</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1217"/>
        <source>Add / update in the global layer</source>
        <translation>在全局层添加 / 更新</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1218"/>
        <source>Add / update in the project layer</source>
        <translation>在工程层添加 / 更新</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="328"/>
        <source>Added or changed in your shell (nothing is selected)</source>
        <translation>在 Shell 中新增或修改（未选中任何项）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="272"/>
        <source>An rc file to source before the environment is read. A broken rc file is reported with its exit status; the capture still returns the environment.</source>
        <translation>在读取环境之前要 source 的 rc 文件。损坏的 rc 文件会连同退出状态一起报告；捕获仍会返回环境。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="363"/>
        <source>Both layers stay in one file; importing never replaces the variables you did not select. Selection file: %1</source>
        <translation>两个层保存在同一个文件中；导入永不替换你未选中的变量。选择文件：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="312"/>
        <source>Cancel capture</source>
        <translation>取消捕获</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="544"/>
        <source>Cancelling the capture…</source>
        <translation>正在取消捕获…</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="307"/>
        <source>Capture from shell</source>
        <translation>从 Shell 捕获</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="244"/>
        <source>Capture from your shell</source>
        <translation>从你的 Shell 捕获</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="530"/>
        <source>Capturing from the shell…</source>
        <translation>正在从 Shell 捕获…</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="236"/>
        <source>Capturing starts one child shell and runs its start-up files. It never changes this application's own environment and it never applies the whole environment — only the variables you select are stored.</source>
        <translation>捕获会启动一个子 Shell 并执行其启动文件。它从不更改本应用自身的环境，也从不应用整个环境 — 只存储你选中的变量。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="775"/>
        <source>Choose a project root before storing into the project layer.</source>
        <translation>在存储到工程层之前，请先选择工程根目录。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="334"/>
        <source>Current</source>
        <translation>当前</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="293"/>
        <source>Current folder</source>
        <translation>当前文件夹</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="354"/>
        <source>Explicitly reveals a secret-shaped value for THIS view: the reveal is not remembered, never reaches a log, and a secret-shaped row can only be stored while it is revealed.</source>
        <translation>为“本次视图”显式显示形似机密的值：显示状态不会被记住，也永不写入日志；形似机密的行只有在已显示时才能存储。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="334"/>
        <source>From shell</source>
        <translation>来自 Shell</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="682"/>
        <source>Global</source>
        <translation>全局</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="301"/>
        <source>Global (all projects)</source>
        <translation>全局（所有工程）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="343"/>
        <source>Import selected</source>
        <translation>导入所选</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="374"/>
        <source>Layer</source>
        <translation>层</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="394"/>
        <source>NAME</source>
        <translation>NAME</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="549"/>
        <source>No capture is running.</source>
        <translation>没有正在进行的捕获。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1047"/>
        <source>No imported variables are stored yet.</source>
        <translation>尚未存储任何导入变量。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1212"/>
        <source>No problems reported by the last request.</source>
        <translation>上一次请求未报告任何问题。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="409"/>
        <source>No problems reported.</source>
        <translation>未报告任何问题。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="849"/>
        <source>No stored row is checked; nothing was removed.</source>
        <translation>未勾选任何已存储行；未移除任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="815"/>
        <source>No variable is checked; nothing was staged.</source>
        <translation>未勾选任何变量；未暂存任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="340"/>
        <source>Only variables the capture ADDED or CHANGED are listed; check the ones to import. A secret-shaped name is masked until you reveal it explicitly.</source>
        <translation>只列出捕获过程中新增或修改的变量；请勾选要导入的项。形似机密的名称会被遮盖，直到你显式显示它。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="264"/>
        <source>Optional explicit program (absolute, or a name on PATH). Required for a custom program.</source>
        <translation>可选的显式程序（绝对路径或 PATH 上的名称）。自定义程序时必填。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="266"/>
        <source>Program:</source>
        <translation>程序：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="300"/>
        <source>Project (overrides global)</source>
        <translation>工程（覆盖全局）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="296"/>
        <source>Project root:</source>
        <translation>工程根目录：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="683"/>
        <source>Project: %1</source>
        <translation>工程：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="274"/>
        <source>RC file:</source>
        <translation>rc 文件：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1202"/>
        <source>Reading the stored selection…</source>
        <translation>正在读取已存储的选择…</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="385"/>
        <source>Reload from disk</source>
        <translation>从磁盘重新加载</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="382"/>
        <source>Remove checked</source>
        <translation>移除勾选项</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="423"/>
        <source>Secret-shaped values are masked again.</source>
        <translation>形似机密的值已重新遮盖。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="421"/>
        <source>Secret-shaped values are shown for this view only; the reveal is not remembered and never reaches a log.</source>
        <translation>形似机密的值仅在本次视图中显示；显示状态不会被记住，也永不写入日志。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="258"/>
        <source>Shell:</source>
        <translation>Shell：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="350"/>
        <source>Show secret-shaped values</source>
        <translation>显示形似机密的值</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="993"/>
        <source>Staged changes discarded; the stored selection is unchanged.</source>
        <translation>已丢弃暂存的更改；已存储的选择未变。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="346"/>
        <source>Stages the checked variables into the selected layer; Apply or OK stores them.</source>
        <translation>把勾选的变量暂存到所选层；“应用”或“确定”会存储它们。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="276"/>
        <source>Start a login shell (-l)</source>
        <translation>启动登录 Shell (-l)</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="278"/>
        <source>Start an interactive shell (-i)</source>
        <translation>启动交互式 Shell (-i)</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="315"/>
        <source>Stops the capture that is in flight. The environment is not applied and the list stays as it was.</source>
        <translation>停止正在进行的捕获。环境不会被应用，列表保持原样。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="305"/>
        <source>Store into:</source>
        <translation>存储到：</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1150"/>
        <source>Stored %1 variable(s) in %2.</source>
        <translation>已在 %2 中存储 %1 个变量。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="360"/>
        <source>Stored selection</source>
        <translation>已存储的选择</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="973"/>
        <source>Storing %1 variable(s) in %2…</source>
        <translation>正在把 %1 个变量存储到 %2…</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="812"/>
        <source>The %1 checked variable(s) are secret-shaped and stay masked; reveal them explicitly before importing.</source>
        <translation>勾选的 %1 个变量形似机密并保持遮盖；导入前请显式显示它们。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1136"/>
        <source>The capture failed (%1); nothing was changed.</source>
        <translation>捕获失败（%1）；未更改任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1108"/>
        <source>The capture found no variable that was added or changed.</source>
        <translation>捕获未发现任何新增或修改的变量。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1130"/>
        <source>The capture timed out and was stopped; nothing was changed. (%1)</source>
        <translation>捕获超时已被停止；未更改任何内容。（%1）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1128"/>
        <source>The capture was cancelled; nothing was changed.</source>
        <translation>捕获已取消；未更改任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="514"/>
        <source>The capture was refused: %1</source>
        <translation>捕获被拒绝：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="287"/>
        <source>The project root of the project layer. Project values override global values with the same name.</source>
        <translation>工程层的工程根目录。同名时工程值覆盖全局值。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1158"/>
        <source>The selection could not be stored (%1); the draft is kept and the file is unchanged.</source>
        <translation>无法存储选择（%1）；草稿保留，文件未变。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="969"/>
        <source>The selection was refused: %1</source>
        <translation>选择被拒绝：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1133"/>
        <source>The shell could not be started; nothing was changed. (%1)</source>
        <translation>无法启动 Shell；未更改任何内容。（%1）</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="257"/>
        <source>The shell family whose start-up chain is captured.</source>
        <translation>要捕获其启动链的 Shell 家族。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1103"/>
        <source>The shell reported a problem (exit status %1); the environment was still read — see the capture report for the stderr tail.</source>
        <translation>Shell 报告了问题（退出状态 %1）；环境仍被读取 — 请查看捕获报告中的 stderr 尾部。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1060"/>
        <source>The stored selection could not be read (%1); the page keeps working and nothing was changed.</source>
        <translation>无法读取已存储的选择（%1）；页面继续可用，未更改任何内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1196"/>
        <source>The stored selection could not be read: %1</source>
        <translation>无法读取已存储的选择：%1</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="868"/>
        <source>The variable name must not be empty.</source>
        <translation>变量名不能为空。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="935"/>
        <source>There is nothing to store.</source>
        <translation>没有可存储的内容。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="498"/>
        <source>This build has no vd-ffi environment ABI.</source>
        <translation>此构建没有 vd-ffi 环境 ABI。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="374"/>
        <source>Value</source>
        <translation>值</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="334"/>
        <source>Variable</source>
        <translation>变量</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="912"/>
        <source>Variable %1 %2 in the %3 layer — press OK or Apply to store it.</source>
        <translation>变量 %1：%2（%3层）— 按“确定”或“应用”存储它。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="885"/>
        <source>Variable %1 is secret-shaped and stays masked; reveal secret values explicitly before adding it.</source>
        <translation>变量 %1 形似机密并保持遮盖；添加前请显式显示机密值。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="303"/>
        <source>Where the selected variables are stored. The project layer is the default; a project value overrides a global value with the same name.</source>
        <translation>所选变量存储的位置。默认是工程层；同名时工程值覆盖全局值。</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="914"/>
        <source>added</source>
        <translation>已新增</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="256"/>
        <source>custom program</source>
        <translation>自定义程序</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="823"/>
        <source>global</source>
        <translation>全局</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="823"/>
        <source>project</source>
        <translation>工程</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1089"/>
        <source>shell: %1 · exit status: %2</source>
        <translation>shell: %1 · 退出状态：%2</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1125"/>
        <source>the capture did not produce an environment</source>
        <translation>捕获未产生环境</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="1062"/>
        <source>unknown reason</source>
        <translation>未知原因</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="914"/>
        <source>updated</source>
        <translation>已更新</translation>
    </message>
    <message>
        <location filename="../src/workspace/settings/settings_dialog.cpp" line="398"/>
        <source>value</source>
        <translation>值</translation>
    </message>
</context>
<context>
    <name>EditorPane</name>
    <message>
        <source>Split Up</source>
        <translation>向上分栏</translation>
    </message>
    <message>
        <source>Split Down</source>
        <translation>向下分栏</translation>
    </message>
    <message>
        <source>Split Left</source>
        <translation>向左分栏</translation>
    </message>
    <message>
        <source>Split Right</source>
        <translation>向右分栏</translation>
    </message>
    <message>
        <source>Close</source>
        <translation>关闭</translation>
    </message>
    <message>
        <source>Close Others</source>
        <translation>关闭其他标签页</translation>
    </message>
    <message>
        <source>Close to the Left</source>
        <translation>关闭左侧标签页</translation>
    </message>
    <message>
        <source>Close to the Right</source>
        <translation>关闭右侧标签页</translation>
    </message>
    <message>
        <source>Close All</source>
        <translation>关闭所有标签页</translation>
    </message>
    <message>
        <source>Copy Path</source>
        <translation>复制路径</translation>
    </message>
</context>
<context>
    <name>FileComparison</name>
    <message>
        <source>Cannot preserve the line endings of %1.</source>
        <translation>无法保留 %1 的换行格式。</translation>
    </message>
    <message>
        <source>%1 has a live comparison buffer. Close its open views before replacing it.</source>
        <translation>%1 仍有打开的比对缓冲区。请关闭其所有视图后再替换此文件。</translation>
    </message>
    <message>
        <source>Cannot open %1 for reading after Save As.</source>
        <translation>另存为后将无法读取 %1。</translation>
    </message>
    <message>
        <source>Saved %1, but could not reopen it: %2</source>
        <translation>已保存 %1，但无法重新打开：%2</translation>
    </message>
    <message>
        <source>Snapshot</source>
        <translation>快照</translation>
    </message>
    <message>
        <source>Undo</source>
        <translation>撤销</translation>
    </message>
    <message>
        <source>Sync scroll</source>
        <translation>同步滚动</translation>
    </message>
    <message>
        <source>Left comparison editor</source>
        <translation>左侧比对编辑器</translation>
    </message>
    <message>
        <source>Right comparison editor</source>
        <translation>右侧比对编辑器</translation>
    </message>
    <message>
        <source>Comparison requires a KTextEditor view.</source>
        <translation>比对需要 KTextEditor 编辑器视图。</translation>
    </message>
    <message>
        <source>  ·  Right only</source>
        <translation>  ·  仅右侧有内容</translation>
    </message>
    <message>
        <source>  ·  Left only</source>
        <translation>  ·  仅左侧有内容</translation>
    </message>
    <message>
        <source>This difference could not be applied.</source>
        <translation>无法应用此差异。</translation>
    </message>
    <message>
        <source>%1 is read-only.</source>
        <translation>%1 为只读。</translation>
    </message>
    <message>
        <source>%1 changed outside this comparison. Resolve the disk change before saving.</source>
        <translation>%1 已在比对之外更改。请处理磁盘上的变更后再保存。</translation>
    </message>
    <message>
        <source>Cannot read %1.</source>
        <translation>无法读取 %1。</translation>
    </message>
    <message>
        <source>%1 exceeds the 8 MiB text comparison limit.</source>
        <translation>%1 超过 8 MiB 的文本比较上限。</translation>
    </message>
    <message>
        <source>%1 is binary or uses an unsupported encoding. Comparison requires UTF-8 text.</source>
        <translation>%1 是二进制文件或使用了不受支持的编码。比较需要 UTF-8 文本。</translation>
    </message>
    <message>
        <source>%1 differs from the open editor. Reload it before comparing.</source>
        <translation>%1 与编辑器中的内容不同。请重新加载后再比较。</translation>
    </message>
    <message>
        <source>%1 exceeds the text comparison limit (8 MiB or 100,000 lines).</source>
        <translation>%1 超过文本比较上限（8 MiB 或 100,000 行）。</translation>
    </message>
    <message>
        <source>Added</source>
        <translation>新增</translation>
    </message>
    <message>
        <source>Removed</source>
        <translation>删除</translation>
    </message>
    <message>
        <source>Changed</source>
        <translation>替换</translation>
    </message>
    <message>
        <source>  [no final newline]</source>
        <translation>  [末尾无换行符]</translation>
    </message>
    <message>
        <source>Previous difference</source>
        <translation>上一处差异</translation>
    </message>
    <message>
        <source>Next difference</source>
        <translation>下一处差异</translation>
    </message>
    <message>
        <source>Undo hunk</source>
        <translation>撤销差异应用</translation>
    </message>
    <message>
        <source>Compare Files</source>
        <translation>比较文件</translation>
    </message>
    <message>
        <source>Save left</source>
        <translation>保存左侧</translation>
    </message>
    <message>
        <source>Save right</source>
        <translation>保存右侧</translation>
    </message>
    <message>
        <source>Apply selected difference to the left</source>
        <translation>将选中的差异应用到左侧</translation>
    </message>
    <message>
        <source>Apply selected difference to the right</source>
        <translation>将选中的差异应用到右侧</translation>
    </message>
    <message>
        <source>Close</source>
        <translation>关闭</translation>
    </message>
    <message>
        <source>Cannot prepare comparison input.</source>
        <translation>无法准备待比较的内容。</translation>
    </message>
    <message>
        <source>Comparison could not run: %1</source>
        <translation>无法执行比较：%1</translation>
    </message>
    <message>
        <source>Comparison could not run. GNU diff is required.</source>
        <translation>无法执行比较，需要 GNU diff。</translation>
    </message>
    <message>
        <source>  ·  Absent at this revision</source>
        <translation>  ·  此修订中不存在</translation>
    </message>
    <message>
        <source>  ·  Read-only</source>
        <translation>  ·  只读</translation>
    </message>
    <message>
        <source>Comparing…</source>
        <translation>正在比较…</translation>
    </message>
    <message>
        <source>No differences</source>
        <translation>没有差异</translation>
    </message>
    <message>
        <source>Difference %1 of %2</source>
        <translation>第 %1 处差异，共 %2 处</translation>
    </message>
    <message>
        <source>%1 differences</source>
        <translation>共 %1 处差异</translation>
    </message>
    <message>
        <source>Applying this difference would exceed the text comparison limit.</source>
        <translation>应用此差异将超过文本比较上限。</translation>
    </message>
    <message>
        <source>The open editor buffer changed. Reopen the comparison before applying a difference.</source>
        <translation>编辑器缓冲区已更改。请重新打开比较后再应用差异。</translation>
    </message>
    <message>
        <source>The open editor buffer changed. Undo could not be applied.</source>
        <translation>编辑器缓冲区已更改，无法撤销。</translation>
    </message>
    <message>
        <source>%1 changed outside this comparison. Reopen it before saving.</source>
        <translation>%1 已在比较窗口之外更改。请重新打开比较后再保存。</translation>
    </message>
    <message>
        <source>Cannot save %1: %2</source>
        <translation>无法保存 %1：%2</translation>
    </message>
    <message>
        <source>Saved %1</source>
        <translation>已保存 %1</translation>
    </message>
    <message>
        <source>Discard comparison changes?</source>
        <translation>要放弃比较中的更改吗？</translation>
    </message>
    <message>
        <source>Discard the applied differences that have not been saved?</source>
        <translation>要放弃已应用但尚未保存的差异吗？</translation>
    </message>
    <message>
        <source>The open editor buffer changed. Its current text has been preserved.</source>
        <translation>编辑器缓冲区已更改，当前文本已保留。</translation>
    </message>
    <message>
        <source>Choose two different files to compare.</source>
        <translation>请选择两个不同的文件进行比较。</translation>
    </message>
    <message>
        <source>Choose left file</source>
        <translation>选择左侧文件</translation>
    </message>
    <message>
        <source>Choose right file</source>
        <translation>选择右侧文件</translation>
    </message>
</context>
<context>
    <name>SignalTrace</name>
    <message>
        <source>From signal</source>
        <translation>起点信号</translation>
    </message>
    <message>
        <source>To signal</source>
        <translation>终点信号</translation>
    </message>
    <message>
        <source>Source location</source>
        <translation>源码位置</translation>
    </message>
    <message>
        <source>No upstream signal identified</source>
        <translation>未识别到上游信号</translation>
    </message>
    <message>
        <source>No downstream signal identified</source>
        <translation>未识别到下游信号</translation>
    </message>
    <message>
        <source>In</source>
        <translation>输入</translation>
    </message>
    <message>
        <source>Out</source>
        <translation>输出</translation>
    </message>
    <message>
        <source>InOut</source>
        <translation>双向</translation>
    </message>
    <message>
        <source>Port %1 (%2)</source>
        <translation>端口 %1（%2）</translation>
    </message>
    <message>
        <source>assign</source>
        <translation>连续赋值 (assign)</translation>
    </message>
    <message>
        <source>procedural</source>
        <translation>过程赋值</translation>
    </message>
    <message>
        <source>Always</source>
        <translation>过程块 (always)</translation>
    </message>
    <message>
        <source>AlwaysComb</source>
        <translation>组合逻辑块 (always_comb)</translation>
    </message>
    <message>
        <source>AlwaysFF</source>
        <translation>时序逻辑块 (always_ff)</translation>
    </message>
    <message>
        <source>AlwaysLatch</source>
        <translation>锁存器逻辑块 (always_latch)</translation>
    </message>
    <message>
        <source>Initial</source>
        <translation>初始块 (initial)</translation>
    </message>
    <message>
        <source>Final</source>
        <translation>结束块 (final)</translation>
    </message>
</context>
<context>
    <name>SvnWorkspaces</name>
    <message>
        <source>Working copy:</source>
        <translation>工作副本：</translation>
    </message>
    <message>
        <source>SVN working copies</source>
        <translation>SVN 工作副本</translation>
    </message>
    <message>
        <source>%1 (%2 changed)</source>
        <translation>%1（%2 项已更改）</translation>
    </message>
    <message>
        <source>%1 (closed)</source>
        <translation>%1（已关闭）</translation>
    </message>
    <message>
        <source>%1 (status unavailable)</source>
        <translation>%1（状态不可用）</translation>
    </message>
    <message>
        <source>Close working copy</source>
        <translation>关闭工作副本</translation>
    </message>
    <message>
        <source>Reopen working copy</source>
        <translation>重新打开工作副本</translation>
    </message>
    <message>
        <source>Project repository</source>
        <translation>工程仓库</translation>
    </message>
    <message>
        <source>Working copy options</source>
        <translation>工作副本选项</translation>
    </message>
    <message>
        <source>Rescan for working copies</source>
        <translation>重新扫描工作副本</translation>
    </message>
    <message>
        <source>Search more project folders</source>
        <translation>搜索更多工程文件夹</translation>
    </message>
    <message>
        <source>Check incoming changes every 5 minutes</source>
        <translation>每 5 分钟检查一次传入更改</translation>
    </message>
    <message>
        <source>This working copy is closed.</source>
        <translation>此工作副本已关闭。</translation>
    </message>
    <message>
        <source>Working-copy search reached its limit.</source>
        <translation>已达到工作副本搜索上限。</translation>
    </message>
    <message>
        <source>No SVN working copies found.</source>
        <translation>未找到 SVN 工作副本。</translation>
    </message>
    <message>
        <source>An SVN write is still running.</source>
        <translation>SVN 写入操作仍在运行。</translation>
    </message>
</context>
<context>
    <name>SvnComparison</name>
    <message>
        <source>This working-copy path has no readable SVN BASE revision.</source>
        <translation>此工作副本路径没有可读取的 SVN BASE 修订。</translation>
    </message>
    <message>
        <source>Reading SVN revisions…</source>
        <translation>正在读取 SVN 修订…</translation>
    </message>
    <message>
        <source>%1 at %2</source>
        <translation>%1（%2）</translation>
    </message>
    <message>
        <source>This file did not exist at that revision.</source>
        <translation>此文件在该修订中不存在。</translation>
    </message>
    <message>
        <source>Cannot read SVN comparison: %1</source>
        <translation>无法读取 SVN 比较数据：%1</translation>
    </message>
    <message>
        <source>The working file is outside the SVN working copy or is not a regular file.</source>
        <translation>工作文件位于 SVN 工作副本之外，或并非常规文件。</translation>
    </message>
    <message>
        <source>%1 · Working Copy</source>
        <translation>%1 · 工作副本</translation>
    </message>
    <message>
        <source>%1 · Editor Buffer</source>
        <translation>%1 · 编辑器缓冲区</translation>
    </message>
</context>
<context>
    <name>WorkbenchInteraction</name>
    <message>
        <source>Dock Left</source>
        <translation>停靠在左侧</translation>
    </message>
    <message>
        <source>Dock Right</source>
        <translation>停靠在右侧</translation>
    </message>
    <message>
        <source>Dock Bottom</source>
        <translation>停靠在底部</translation>
    </message>
    <message>
        <source>Dock Panel</source>
        <translation>停靠面板</translation>
    </message>
    <message>
        <source>Float Panel</source>
        <translation>浮动面板</translation>
    </message>
    <message>
        <source>Hide Panel</source>
        <translation>隐藏面板</translation>
    </message>
    <message>
        <source>Moving %1</source>
        <translation>正在移动 %1</translation>
    </message>
</context>
<context>
    <name>vedit::workspace::diagnostics::DiagnosticsPanel</name>
    <message>
        <source>Go to Symbol</source>
        <translation>转到符号</translation>
    </message>
    <message>
        <source>Copy Symbol</source>
        <translation>复制符号</translation>
    </message>
</context>
<context>
    <name>vedit::workspace::diagnostics::ProjectLintPanel</name>
    <message>
        <source>Go to Diagnostic</source>
        <translation>转到诊断位置</translation>
    </message>
    <message>
        <source>Copy File Path</source>
        <translation>复制文件路径</translation>
    </message>
</context>
<context>
    <name>vedit::workspace::module_tree::InterfacePanel</name>
    <message>
        <source>Go to Port Declaration</source>
        <translation>转到端口声明</translation>
    </message>
    <message>
        <source>Copy Cell</source>
        <translation>复制单元格</translation>
    </message>
</context>
<context>
    <name>vedit::workspace::module_tree::ModuleTreePanel</name>
    <message>
        <source>Go to Instantiation</source>
        <translation>转到例化位置</translation>
    </message>
    <message>
        <source>Copy Relative File Path</source>
        <translation>复制文件相对路径</translation>
    </message>
    <message>
        <source>Go to Definition</source>
        <translation>转到定义</translation>
    </message>
    <message>
        <source>Copy Instance Path</source>
        <translation>复制实例路径</translation>
    </message>
</context>
<context>
    <name>vedit::workspace::vcs::VcsHistoryPanel</name>
    <message>
        <source>Subversion Project History</source>
        <translation>Subversion 项目历史</translation>
    </message>
    <message>
        <source>Action</source>
        <translation>变更类型</translation>
    </message>
    <message>
        <source>Select a revision to see its changed files.</source>
        <translation>选择修订以查看其中更改的文件。</translation>
    </message>
    <message>
        <source>Could not read changed files: %1</source>
        <translation>无法读取已更改的文件：%1</translation>
    </message>
    <message>
        <source>No changed files in this revision.</source>
        <translation>此修订中没有已更改的文件。</translation>
    </message>
    <message>
        <source>Working-copy repository</source>
        <translation>工作副本的仓库</translation>
    </message>
    <message>
        <source>Add SVN Repository…</source>
        <translation>添加 SVN 仓库…</translation>
    </message>
    <message>
        <source>Remove Saved Repository</source>
        <translation>移除已保存的仓库</translation>
    </message>
    <message>
        <source>Compare This Revision With BASE</source>
        <translation>将此修订与基准版本 (BASE) 比较</translation>
    </message>
    <message>
        <source>Add SVN Repository</source>
        <translation>添加 SVN 仓库</translation>
    </message>
    <message>
        <source>Repository URL</source>
        <translation>仓库 URL</translation>
    </message>
    <message>
        <source>Enter a valid SVN repository URL without embedded credentials.</source>
        <translation>请输入有效的 SVN 仓库 URL，且 URL 中不能包含凭据。</translation>
    </message>
    <message>
        <source>Could not create the SVN repository settings directory.</source>
        <translation>无法创建 SVN 仓库设置目录。</translation>
    </message>
    <message>
        <source>Could not save SVN repositories: %1</source>
        <translation>无法保存 SVN 仓库：%1</translation>
    </message>
    <message>
        <source>Changed Files</source>
        <translation>已更改的文件</translation>
    </message>
    <message>
        <source>Open Working File</source>
        <translation>打开工作副本文件</translation>
    </message>
    <message>
        <source>Compare Revisions…</source>
        <translation>比较修订…</translation>
    </message>
    <message>
        <source>Compare With Working Copy</source>
        <translation>与工作副本比较</translation>
    </message>
    <message>
        <source>Compare With BASE</source>
        <translation>与 BASE 比对</translation>
    </message>
    <message>
        <source>Compare With Version Before Change</source>
        <translation>与改动前比对</translation>
    </message>
    <message>
        <source>Compare With Current File</source>
        <translation>与当前文件比对</translation>
    </message>
    <message>
        <source>Checking for an SVN BASE revision…</source>
        <translation>正在检查 SVN BASE 修订…</translation>
    </message>
    <message>
        <source>Compare With BASE (unavailable)</source>
        <translation>与 BASE 比对（不可用）</translation>
    </message>
    <message>
        <source>This working-copy path has no readable SVN BASE revision.</source>
        <translation>此工作副本路径没有可读取的 SVN BASE 修订。</translation>
    </message>
    <message>
        <source>Open an SVN file to see its history.</source>
        <translation>打开 SVN 文件即可查看其历史。</translation>
    </message>
    <message>
        <source>Showing the latest %1 file revisions.</source>
        <translation>正在显示此文件最近的 %1 个修订。</translation>
    </message>
    <message>
        <source>Copy Revision Number</source>
        <translation>复制修订号</translation>
    </message>
    <message>
        <source>Copy Commit Message</source>
        <translation>复制提交说明</translation>
    </message>
    <message>
        <source>Compare Revisions</source>
        <translation>比较修订</translation>
    </message>
    <message>
        <source>Open This Revision</source>
        <translation>打开此修订</translation>
    </message>
    <message>
        <source>Compare SVN Revisions</source>
        <translation>比较 SVN 修订</translation>
    </message>
    <message>
        <source>Enter two revisions separated by a comma, for example r12, r34.</source>
        <translation>请输入两个以逗号分隔的修订号，例如 r12, r34。</translation>
    </message>
    <message>
        <source>Enter two different revision numbers.</source>
        <translation>请输入两个不同的修订号。</translation>
    </message>
    <message>
        <source>Search text or revision (r123)</source>
        <translation>搜索文本或修订号（r123）</translation>
    </message>
    <message>
        <source>Subversion Repository History</source>
        <translation>Subversion 仓库历史</translation>
    </message>
    <message>
        <source>Subversion File History</source>
        <translation>Subversion 文件历史</translation>
    </message>
    <message>
        <source>Revision</source>
        <translation>修订</translation>
    </message>
    <message>
        <source>No revisions touch this file.</source>
        <translation>此文件没有相关修订。</translation>
    </message>
    <message>
        <source>No file revisions match the search.</source>
        <translation>没有符合搜索条件的文件修订。</translation>
    </message>
    <message>
        <source>Compare With Previous Revision</source>
        <translation>与上次修订比较</translation>
    </message>
    <message>
        <source>Compare selected</source>
        <translation>比较选中项</translation>
    </message>
</context>
<context>
    <name>vedit::workspace::vcs::VcsPanel</name>
    <message>
        <source>Current File: SVN History</source>
        <translation>当前文件：SVN 历史</translation>
    </message>
    <message>
        <source>Current File: Compare With SVN BASE</source>
        <translation>当前文件：与 SVN BASE 比对</translation>
    </message>
    <message>
        <source>Open HEAD Revision</source>
        <translation>打开最新修订 (HEAD)</translation>
    </message>
    <message>
        <source>Entire working copy</source>
        <translation>整个工作副本</translation>
    </message>
    <message>
        <source>Use Previous Message…</source>
        <translation>使用以前的提交说明…</translation>
    </message>
    <message>
        <source>No previous commit messages.</source>
        <translation>没有以前的提交说明。</translation>
    </message>
    <message>
        <source>Previous SVN Commit Messages</source>
        <translation>以前的 SVN 提交说明</translation>
    </message>
    <message>
        <source>Commit message</source>
        <translation>提交说明</translation>
    </message>
    <message>
        <source>Renamed %1 to %2.</source>
        <translation>已将 %1 重命名为 %2。</translation>
    </message>
    <message>
        <source>Delete Unversioned Paths…</source>
        <translation>删除未纳入版本控制的路径…</translation>
    </message>
    <message>
        <source>Delete Unversioned Paths?</source>
        <translation>要删除未纳入版本控制的路径吗？</translation>
    </message>
    <message>
        <source>Permanently delete these selected paths and any contained files?
%1</source>
        <translation>要永久删除以下选中的路径及其中的所有文件吗？
%1</translation>
    </message>
    <message>
        <source>Confirm Permanent Deletion</source>
        <translation>确认永久删除</translation>
    </message>
    <message>
        <source>SVN cannot recover unversioned files.</source>
        <translation>SVN 无法恢复未纳入版本控制的文件。</translation>
    </message>
    <message>
        <source>Compare With…</source>
        <translation>比较对象…</translation>
    </message>
    <message>
        <source>BASE</source>
        <translation>基准版本 (BASE)</translation>
    </message>
    <message>
        <source>HEAD</source>
        <translation>最新版本 (HEAD)</translation>
    </message>
    <message>
        <source>Revision…</source>
        <translation>指定修订…</translation>
    </message>
    <message>
        <source>Compare With SVN Revision</source>
        <translation>与 SVN 修订比较</translation>
    </message>
    <message>
        <source>Revision number</source>
        <translation>修订号</translation>
    </message>
    <message>
        <source>Enter a revision such as r42.</source>
        <translation>请输入修订号，例如 r42。</translation>
    </message>
    <message>
        <source>File History…</source>
        <translation>文件历史…</translation>
    </message>
    <message>
        <source>SVN Actions</source>
        <translation>SVN 操作</translation>
    </message>
    <message>
        <source>· %1 incoming</source>
        <translation>· %1 项传入更改</translation>
    </message>
    <message>
        <source>%1 SVN conflict(s) need attention.</source>
        <translation>有 %1 个 SVN 冲突需要处理。</translation>
    </message>
    <message>
        <source>Checked out %1.</source>
        <translation>已检出 %1。</translation>
    </message>
    <message>
        <source>Check working-copy status for partial changes.</source>
        <translation>请检查工作副本状态，确认是否已应用部分更改。</translation>
    </message>
    <message>
        <source>Check Out SVN Repository…</source>
        <translation>检出 SVN 仓库…</translation>
    </message>
    <message>
        <source>Open Working File</source>
        <translation>打开工作副本文件</translation>
    </message>
    <message>
        <source>File History</source>
        <translation>文件历史</translation>
    </message>
    <message>
        <source>Compare With BASE</source>
        <translation>与基准版本 (BASE) 比较</translation>
    </message>
    <message>
        <source>Compare With HEAD</source>
        <translation>与最新版本 (HEAD) 比较</translation>
    </message>
    <message>
        <source>Commit Selected…</source>
        <translation>提交选中项…</translation>
    </message>
    <message>
        <source>Commit Changelist…</source>
        <translation>提交变更列表…</translation>
    </message>
    <message>
        <source>Set Changelist…</source>
        <translation>设置变更列表…</translation>
    </message>
    <message>
        <source>Set Changelist</source>
        <translation>设置变更列表</translation>
    </message>
    <message>
        <source>Changelist name</source>
        <translation>变更列表名称</translation>
    </message>
    <message>
        <source>Remove From Changelist</source>
        <translation>从变更列表移除</translation>
    </message>
    <message>
        <source>Resolve Selected…</source>
        <translation>解决选中项的冲突…</translation>
    </message>
    <message>
        <source>Resolve All Conflicts…</source>
        <translation>解决所有冲突…</translation>
    </message>
    <message>
        <source>Revert All Changes…</source>
        <translation>还原所有更改…</translation>
    </message>
    <message>
        <source>Rename With SVN…</source>
        <translation>通过 SVN 重命名…</translation>
    </message>
    <message>
        <source>Rename With SVN</source>
        <translation>通过 SVN 重命名</translation>
    </message>
    <message>
        <source>New working-copy relative path</source>
        <translation>新的工作副本相对路径</translation>
    </message>
    <message>
        <source>Ignore File or Pattern…</source>
        <translation>忽略文件或匹配模式…</translation>
    </message>
    <message>
        <source>Ignore in SVN</source>
        <translation>在 SVN 中忽略</translation>
    </message>
    <message>
        <source>Pattern in this directory (blank for this exact name)</source>
        <translation>当前目录中的匹配模式（留空则仅忽略此名称）</translation>
    </message>
    <message>
        <source>Show Patch for Selected</source>
        <translation>显示选中项的补丁</translation>
    </message>
    <message>
        <source>Show Patch for All Changes</source>
        <translation>显示所有更改的补丁</translation>
    </message>
    <message>
        <source>Show Patch for Changelist</source>
        <translation>显示变更列表的补丁</translation>
    </message>
    <message>
        <source>Create Branch…</source>
        <translation>创建分支…</translation>
    </message>
    <message>
        <source>Switch Branch…</source>
        <translation>切换分支…</translation>
    </message>
    <message>
        <source>Merge Branch…</source>
        <translation>合并分支…</translation>
    </message>
    <message>
        <source>Clean Up Working Copy</source>
        <translation>清理工作副本</translation>
    </message>
    <message>
        <source>Refresh Remote Changes</source>
        <translation>刷新远程更改</translation>
    </message>
    <message>
        <source>Check Out SVN Repository</source>
        <translation>检出 SVN 仓库</translation>
    </message>
    <message>
        <source>Choose Parent Directory…</source>
        <translation>选择上级目录…</translation>
    </message>
    <message>
        <source>Repository URL</source>
        <translation>仓库 URL</translation>
    </message>
    <message>
        <source>Local parent directory</source>
        <translation>本地上级目录</translation>
    </message>
    <message>
        <source>New directory name</source>
        <translation>新目录名称</translation>
    </message>
    <message>
        <source>Choose Parent Directory</source>
        <translation>选择上级目录</translation>
    </message>
    <message>
        <source>Changelist %1</source>
        <translation>变更列表 %1</translation>
    </message>
    <message>
        <source>Commit to SVN</source>
        <translation>提交到 SVN</translation>
    </message>
    <message>
        <source>Commit message for
%1</source>
        <translation>以下内容的提交说明
%1</translation>
    </message>
    <message>
        <source>Create SVN Branch</source>
        <translation>创建 SVN 分支</translation>
    </message>
    <message>
        <source>Switch SVN Branch</source>
        <translation>切换 SVN 分支</translation>
    </message>
    <message>
        <source>Merge SVN Branch</source>
        <translation>合并 SVN 分支</translation>
    </message>
    <message>
        <source>Repository-relative URL (for example ^/branches/topic)</source>
        <translation>相对于仓库的 URL（例如 ^/branches/topic）</translation>
    </message>
    <message>
        <source>Commit message for the repository copy</source>
        <translation>仓库复制操作的提交说明</translation>
    </message>
    <message>
        <source>Apply %1 to this working copy? Local changes may conflict.</source>
        <translation>要将 %1 应用到此工作副本吗？本地更改可能会发生冲突。</translation>
    </message>
    <message>
        <source>Mark SVN Conflicts Resolved?</source>
        <translation>要将 SVN 冲突标记为已解决吗？</translation>
    </message>
    <message>
        <source>Use the current working contents of these paths?
%1</source>
        <translation>要使用以下路径在工作副本中的当前内容吗？
%1</translation>
    </message>
    <message>
        <source>Confirm Conflict Resolution</source>
        <translation>确认解决冲突</translation>
    </message>
    <message>
        <source>Confirm you have reviewed the working contents and resolved the conflicts.</source>
        <translation>请确认已检查工作副本内容并解决冲突。</translation>
    </message>
    <message>
        <source>Revert SVN Changes?</source>
        <translation>要还原 SVN 更改吗？</translation>
    </message>
    <message>
        <source>Discard local changes in these paths?
%1</source>
        <translation>要放弃以下路径中的本地更改吗？
%1</translation>
    </message>
    <message>
        <source>Confirm Permanent Revert</source>
        <translation>确认永久还原</translation>
    </message>
    <message>
        <source>The reverted local edits cannot be recovered from SVN.</source>
        <translation>已还原的本地编辑无法从 SVN 恢复。</translation>
    </message>
    <message>
        <source>Checking for incoming changes…</source>
        <translation>正在检查传入更改…</translation>
    </message>
    <message>
        <source>Generating SVN patch…</source>
        <translation>正在生成 SVN 补丁…</translation>
    </message>
    <message>
        <source>Incoming SVN Changes</source>
        <translation>SVN 传入更改</translation>
    </message>
    <message>
        <source>The working copy is up to date.</source>
        <translation>工作副本已是最新版本。</translation>
    </message>
    <message>
        <source>Update Selected</source>
        <translation>更新选中项</translation>
    </message>
    <message>
        <source>Update Selected SVN Paths?</source>
        <translation>要更新选中的 SVN 路径吗？</translation>
    </message>
    <message>
        <source>SVN Patch</source>
        <translation>SVN 补丁</translation>
    </message>
    <message>
        <source>There are no versioned changes in this scope.</source>
        <translation>此范围内没有受版本控制的更改。</translation>
    </message>
    <message>
        <source>Copy Patch</source>
        <translation>复制补丁</translation>
    </message>
    <message>
        <source>Save Patch…</source>
        <translation>保存补丁…</translation>
    </message>
    <message>
        <source>Save SVN Patch</source>
        <translation>保存 SVN 补丁</translation>
    </message>
    <message>
        <source>Patch files (*.patch *.diff)</source>
        <translation>补丁文件 (*.patch *.diff)</translation>
    </message>
    <message>
        <source>Could not save SVN patch: %1</source>
        <translation>无法保存 SVN 补丁：%1</translation>
    </message>
    <message>
        <source>The working file is unavailable.</source>
        <translation>工作副本文件不可用。</translation>
    </message>
</context>
</TS>
