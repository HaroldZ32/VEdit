# VEdit 0.6.3 公开发布验收

PR #53 合入 `main` 的提交是 `042525727b9367690cfca29d21ce858520ec1a3d`，Git 树为 `7dce8b8ec5b627fd5543eb62eef4f241bde82252`。`git ls-remote` 与 GitHub Git API 均确认 annotated `v0.6.3` 对象 `dbe0464a6a0487dec126d1b7271ddb578d258320` 指向该提交。Release `469058047` 于 `2026-12-04T11:18:50Z` 公开，`draft=false`、`prerelease=false`。[发布 PR](https://github.com/HaroldZ32/VEdit/pull/53) · [公开 Release API](https://api.github.com/repos/HaroldZ32/VEdit/releases/tags/v0.6.3)

由 tag push 触发的 Actions 运行 `47316441212` 第 1 次尝试的六项作业均通过。Qt6 作业报告 `vedit-app 0.6.3`，xcb 与 offscreen 冒烟均通过，CTest 110 项中 102 项通过、8 项跳过、0 项失败。打包作业报告两次 `F2-ISOLATION PASS`、CentOS 7 用户态应用自检 325 项通过，以及 `centos7_smoke_exit=0`、`centos7_no_vcs_exit=0`。CentOS 7 容器使用 runner 的内核。[第 1 次尝试](https://github.com/HaroldZ32/VEdit/actions/runs/47316441212/attempts/1) · [Qt6 作业](https://github.com/HaroldZ32/VEdit/actions/runs/47316441212/job/144987747358) · [打包作业](https://github.com/HaroldZ32/VEdit/actions/runs/47316441212/job/144995827461)

## 附件

从发布作业日志提取了实际下载的四个 Actions 制品 ID 和载荷清单。经 Actions API 摘要核验的打包日志 ZIP `15833888953` 中，`package/81-release-assets.tsv` 的名称、大小、载荷 SHA-256 与发布作业及匿名 Release API 四项一致。Actions 清单 ZIP `15834048739` 也通过 API 的 ZIP 摘要核验，解出的 `SHA256SUMS` 与匿名下载的文件逐字节一致。[发布作业](https://github.com/HaroldZ32/VEdit/actions/runs/47316441212/job/145005898925) · [打包日志制品](https://github.com/HaroldZ32/VEdit/actions/runs/47316441212/artifacts/15833888953) · [校验清单制品](https://github.com/HaroldZ32/VEdit/actions/runs/47316441212/artifacts/15834048739)

使用 `curl -q --fail --silent --show-error --location --proto '=https' --proto-redir '=https'` 从公开附件链接匿名下载。三个包的完整响应体通过 Python `hashlib.sha256` 流式计算哈希并计数，每次读取 1 MiB。三条下载命令均退出 0，实际字节数和哈希与打包记录、发布作业、公开 API 及 `SHA256SUMS` 一致。下载的清单为 281 字节，同样验证了实际字节数和 SHA-256。附件身份及实测结果见 [assets.tsv](assets.tsv)。[公开附件列表](https://github.com/HaroldZ32/VEdit/releases/expanded_assets/v0.6.3)

## 公开文档

匿名访问发布页、展开附件、仓库首页、默认分支手册及版本说明、tag 手册均返回 HTTP 200。`releases/latest` 指向 `v0.6.3`。公开发布正文与标签下 `docs/releases/0.6.3.md` 一致，比较时统一换行并忽略文件末尾换行。默认分支和标签的 README、手册、版本说明原文与发布提交逐字节一致。页面解析确认首页的发布页、最新版、手册、版本说明链接，以及手册的安装章节锚点和发布正文中的版本手册链接均有效。[仓库首页](https://github.com/HaroldZ32/VEdit) · [公开发布页](https://github.com/HaroldZ32/VEdit/releases/tag/v0.6.3) · [版本手册](https://github.com/HaroldZ32/VEdit/blob/v0.6.3/docs/USER_GUIDE.md)

首页实际图片返回 HTTP 200，为 1440 × 900 PNG，188606 字节，SHA-256 `16080eacaffae1ae254d1ae40ad704214dd5b6d28ae2eb22a5ef19f2aa0ab87e`，与发布提交中的图片逐字节一致。README 的替代文本标注截图取自 VEdit 0.6.0。此次公开核验覆盖图片交付，候选界面和 About 对话框需使用候选程序另行验收。[首页图片](https://github.com/HaroldZ32/VEdit/raw/main/docs/images/vedit-workbench.png)
