# VEdit 0.6.1 公开发布验收

**通过。** 正式发布 ID `466961462`，发布时间 2026-12-02T22:10:46Z。2026-12-02T22:11:12Z 至 22:13:41Z，匿名 `curl` 访问 tag 和 `latest` 的 Release API，均取得同一发布，`draft=false`、`prerelease=false`。网站最新版入口跳转到该发布页。API `target_commitish` 为 `b51ed893be10a5192402159cc3aa5f483e41003d`。公开 tag ref 指向 annotated tag 对象 `d50a360728b77545021cedc38e0ec150213f9df3`，该对象指向同一个 PR #44 的 `main` 合并提交。 [发布页](https://github.com/HaroldZ32/VEdit/releases/tag/v0.6.1) · [最新版 API](https://api.github.com/repos/HaroldZ32/VEdit/releases/latest) · [tag 对象](https://api.github.com/repos/HaroldZ32/VEdit/git/tags/d50a360728b77545021cedc38e0ec150213f9df3) · [PR #44](https://github.com/HaroldZ32/VEdit/pull/44)

## 同一工作流的制品交接

`gh api` 核对 `release.yml` 的 `push` 事件、`v0.6.1` ref 和提交。运行 `46968294675` 第 2 次尝试于 2026-12-02T22:10:49Z 成功结束，七个作业均为 `success`。Scala 离线缓存作业 21:53:28Z 通过，三种格式打包与 CentOS 7 验证 22:09:05Z 通过，发布作业 22:10:48Z 通过。 [第 1 次运行记录](attempt-1.md) · [第 2 次运行](https://github.com/HaroldZ32/VEdit/actions/runs/46968294675/attempts/2) · [Scala](https://github.com/HaroldZ32/VEdit/actions/runs/46968294675/job/143813992221) · [打包与 CentOS 7](https://github.com/HaroldZ32/VEdit/actions/runs/46968294675/job/143815202099) · [发布](https://github.com/HaroldZ32/VEdit/actions/runs/46968294675/job/143825199315)

打包日志确认下载了本次运行原有的 `slang-1`（`15653387909`）、`qt6-package-inputs-1`（`15656503339`）及重试生成的 `scala-payload-2`（`15660675025`）。发布日志确认下载了第 2 次尝试生成的 AppImage（`15660397368`）、tarball（`15659627622`）、安装包（`15659652719`）与校验清单（`15661085793`）。Actions API 确认这些 artifact 均归属运行 `46968294675` 和同一标签提交。 [运行的 artifacts](https://github.com/HaroldZ32/VEdit/actions/runs/46968294675#artifacts)

从 Actions 下载的打包日志 ZIP 和清单 ZIP 均用 `stat`、`sha256sum --check --strict` 核对 Actions API 的字节数和摘要。打包日志 ZIP 为 720333 字节，SHA-256 `9f7e6427abc19c5b64dd2e44c44544d883f12a21cc8c6ff39295add3c1f2f271`。其中 `package/81-release-assets.tsv` 与发布作业重算的四条记录、公开 Release 附件 API 和独立下载结果完全一致。清单 ZIP 为 322 字节，SHA-256 `2e3a7b24ef7fdf97affb8a9cffac320814159624a799c3ecdfda7120c5c34e5a`。用 `unzip -p` 提取的 `SHA256SUMS` 与公开附件经 `cmp` 确认逐字节相同。 [打包日志 artifact](https://github.com/HaroldZ32/VEdit/actions/runs/46968294675/artifacts/15659732787) · [清单 artifact](https://github.com/HaroldZ32/VEdit/actions/runs/46968294675/artifacts/15661085793)

## 公开下载

附件 API 恰好返回下列四项，状态均为 `uploaded`。对 `browser_download_url` 使用匿名 `curl --location`，四项均返回 HTTP 200 并下载完整文件。`sha256sum --check --strict SHA256SUMS` 对三个包逐个输出 `OK`。下表的四行均由本地 `stat` 和 `sha256sum` 实测，与附件 API 的 `size` 和 `digest` 以及同次运行的打包清单逐项一致。 [附件 API](https://api.github.com/repos/HaroldZ32/VEdit/releases/466961462/assets)

| 文件 | GitHub 附件 ID | 字节数 | SHA-256 |
| --- | ---: | ---: | --- |
| [SHA256SUMS](https://github.com/HaroldZ32/VEdit/releases/download/v0.6.1/SHA256SUMS) | 824324994 | 281 | `96109d9ac422415edc86b02f49dda9525e91486bf9d63ab850f8ee9bc0d5f860` |
| [VEdit-0.6.1-x86_64.AppImage](https://github.com/HaroldZ32/VEdit/releases/download/v0.6.1/VEdit-0.6.1-x86_64.AppImage) | 824324996 | 1078495736 | `e5ed61fca95281540cbb577b5d5e2ae52c030ea5ec1d9bc98a53d587a2ddce7b` |
| [VEdit-0.6.1-x86_64.run](https://github.com/HaroldZ32/VEdit/releases/download/v0.6.1/VEdit-0.6.1-x86_64.run) | 824324993 | 1618790962 | `c80fb853fbae6f7dbcbe18a1731c93964e7fcf4dc4dfc5edb278abf62da346fd` |
| [vedit-0.6.1-linux-x86_64.tar.gz](https://github.com/HaroldZ32/VEdit/releases/download/v0.6.1/vedit-0.6.1-linux-x86_64.tar.gz) | 824324997 | 1618789663 | `d3ecad5b9d9db6ce74dc3158283675bdf1895cba99ad6d5d04047289d35963d5` |

## 发行说明与文档链接

GitHub 实际渲染的默认分支 README 包含最新版下载、正式发布页、用户手册、发布说明和工作台截图入口。匿名请求返回 HTTP 200，手册中的附录 A 和 D 锚点存在。`main` 及 `v0.6.1` 的 README、用户手册、发布说明和截图均通过 `cmp` 与合并提交中的原始文件逐字节对照。截图为 188606 字节，SHA-256 `16080eacaffae1ae254d1ae40ad704214dd5b6d28ae2eb22a5ef19f2aa0ab87e`。 [首页](https://github.com/HaroldZ32/VEdit) · [用户手册](https://github.com/HaroldZ32/VEdit/blob/v0.6.1/docs/USER_GUIDE.md) · [工作台截图](https://github.com/HaroldZ32/VEdit/raw/main/docs/images/vedit-workbench.png)

匿名 Release API 的 `.body` 与标签提交及默认分支的发布说明通过 `cmp` 逐字节核对，均为 2932 字节，SHA-256 `23ade8185a67e765e3aa4e09a062a46363665c7e84f299a92790f4be39c37c76`。正式发布页渲染了该正文，其中的 PR #43 和标签手册链接均已访问，返回 HTTP 200。 [正式发布页](https://github.com/HaroldZ32/VEdit/releases/tag/v0.6.1) · [发布说明源码](https://github.com/HaroldZ32/VEdit/blob/b51ed893be10a5192402159cc3aa5f483e41003d/docs/releases/0.6.1.md) · [PR #43](https://github.com/HaroldZ32/VEdit/pull/43)
