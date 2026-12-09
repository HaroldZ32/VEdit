# 原生补全与大纲实时诊断

两版 AppImage 的合成工程对照均未复现大纲刷新期间基础补全失效。自动补全窗口在 Slang 为同一份未保存缓冲发布 9,567 条诊断前后都可见。发布后按 Enter，编辑器实际插入 `localparam`。 [新版发布后截图](latest-with-published-outline.png) · [旧版发布后截图](prior-with-published-outline.png) · [事件时间与缓冲区验证](diagnostic-publication.txt)

| 测试条件 | 结果 |
| --- | --- |
| 12,711 行 Verilog，已导入两源文件的工程，保存态已产生 9,565 个标记 | 输入 `zxqv` 弹出 `zxqvector` 与 `zxqvertex`，Enter 插入第一项。Ctrl+Space 打开列表，Down 选中第二项，Tab 插入 `zxqvertex`。输入 `localp` 可自动或手动补为 `localparam`。两包一致。 |
| 同一大文件作为单独文件打开 | 两包的同文件单词和关键字均可自动与手动补全。 |
| 工程清单引用未生成的文件，真实目录终止失败 | 旧包大纲仍等待目录，新包继续检查当前文件。两包在各自状态下均能接受同文件与关键字补全。 |
| 在提取副本中人为延迟目录 CLI 5 秒 | 大纲显示正等待导入的工程文件时，自动同文件补全仍绘制并可选中。 |
| 快速追加并删去前缀字符，切换至另一文件再切回 | 两包快速编辑后仍接受同文件补全。新版切回后仍可接受本文件补全。在项目中存在但未打开的 `qwmperidot` 无跨文件候选，新版访问该文件并保留它的标签后，原文件仍只保留输入的 `qwmp`。 |

[状态与缓冲区结果](state-matrix.txt) · [同文件自动弹窗](current-auto-word.png) · [手动选中第二项](prior-manual-selected.png) · [等待目录时的弹窗](current-import-wait-popup.png) · [旧包目录失败时的弹窗](prior-failure-popup.png)

两包使用全新 HOME、XDG、D-Bus、Xvfb xcb 和解包运行模式。正常工程以合成的已导入清单启动，故障组只在清单中追加一个不存在的文件。等待组在私有提取副本的 `--ast-json` 启动前延迟，随后调用同一实包的 Slang。各次测试使用真实 X11 键鼠事件，剪贴板对比确认缓冲实际插入内容，磁盘 HDL 校验和始终未变。一次初始单独文件运行的光标仍停在第一行，已排除该结果并重新定位重放。以上结果覆盖所列夹具和设置，原用户工程与现场复现条件仍未知。
