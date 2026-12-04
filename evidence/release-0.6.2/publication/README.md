# VEdit 0.6.2 发布验收

## PR #50 与发布来源

| 核对项 | 实测结果 |
| --- | --- |
| 冻结提交 | `4d90991650a14e9ae51db15b77cb4f53da3bb6cc` |
| PR 合并测试提交 | `39a93ee27c3f5d04e61e6f05cdcce7d68f1425fd` |
| PR 合入 `main` 的提交 | `53e03bf4a3fb666e8846801823e679e7c27bd698`，两个父提交分别为 `b51ed893be10a5192402159cc3aa5f483e41003d` 与冻结提交 |
| 三个提交的 Git 树 | `378f4105f5964cffc209987d211bf3c17ea0008a` |
| Annotated `v0.6.2` tag 对象 | `5425140c5b541f0da7c4dc079b4d852151d5b025`，解引用为 `53e03bf4a3fb666e8846801823e679e7c27bd698` |

`git ls-remote origin refs/heads/main refs/tags/v0.6.2 'refs/tags/v0.6.2^{}'`、`git rev-parse HEAD 'HEAD^{tree}'` 以及 GitHub `pulls/50`、`git/ref/tags/v0.6.2`、`git/tags/{tag-object}`、`git/commits/{sha}` 返回一致。来源校验作业在日志中显示检出了发布提交，并通过 annotated tag 与 `main` 第一父链合并检查。[PR #50](https://github.com/HaroldZ32/VEdit/pull/50) · [来源校验作业](https://github.com/HaroldZ32/VEdit/actions/runs/47248917618/job/144759255051)

PR `ci` 的第 1 次尝试完成且成功。`gh api --method GET repos/HaroldZ32/VEdit/actions/runs/47242904439/attempts/1/jobs` 返回五个成功作业。逐一读取作业日志，均确认检出合并测试提交。Qt6 作业报告 107 项 CTest 中 100 通过、7 跳过、0 失败（[CTest 日志制品](https://github.com/HaroldZ32/VEdit/actions/runs/47242904439/artifacts/15793172525)）；PR 打包上传三个包及校验清单，从同次尝试下载的清单与其打包日志一致。[PR 运行 47242904439，第 1 次尝试](https://github.com/HaroldZ32/VEdit/actions/runs/47242904439/attempts/1)

| PR 作业 | 结果 |
| --- | --- |
| [固定版本 Slang](https://github.com/HaroldZ32/VEdit/actions/runs/47242904439/job/144737816489) | 成功，二进制校验通过 |
| [Rust 服务与 C ABI](https://github.com/HaroldZ32/VEdit/actions/runs/47242904439/job/144741032601) | 成功 |
| [Qt6 构建与检查](https://github.com/HaroldZ32/VEdit/actions/runs/47242904439/job/144743970472) | 成功 |
| [Scala 离线依赖](https://github.com/HaroldZ32/VEdit/actions/runs/47242904439/job/144737815749) | 成功 |
| [Qt6 打包与 CentOS 7 验证](https://github.com/HaroldZ32/VEdit/actions/runs/47242904439/job/144752012472) | 成功，清单制品 `15793099189` |

## Tag 工作流第 1 次尝试

`release` 由 `v0.6.2` 的 tag push 触发，`head_sha` 为 `53e03bf4a3fb666e8846801823e679e7c27bd698`。第 1 次尝试通过了来源、Slang、Scala、Rust/C ABI 和 Qt6 门禁，打包作业的 `Build and verify all three formats` 步骤失败，发布作业被跳过。[运行 47248917618，第 1 次尝试](https://github.com/HaroldZ32/VEdit/actions/runs/47248917618/attempts/1) · [失败的打包作业](https://github.com/HaroldZ32/VEdit/actions/runs/47248917618/job/144771701563)

`gh api --allow-escape-sequences repos/HaroldZ32/VEdit/actions/artifacts/15801973634/zip` 下载日志制品，`unzip -p … package/70-centos7-probe.log` 定位到 `CHECK save.shortcut.runtime-unguarded-turn-keeps-duplicate FAIL bindings=1`。该次 CentOS 7 应用自检 325 项中有 1 项失败，`centos7_smoke_exit=1`。F2 隔离和无宿主 Git/SVN 启动通过。PR 上的同树打包检查曾通过：从 PR 日志制品提取同一个 `package/70-centos7-probe.log`，该项报告 `PASS bindings=2`，325 项全通过，`centos7_smoke_exit=0`。两次托管结果有差异，失败原因还未确定。[失败日志制品](https://github.com/HaroldZ32/VEdit/actions/runs/47248917618/artifacts/15801973634) · [PR 日志制品](https://github.com/HaroldZ32/VEdit/actions/runs/47242904439/artifacts/15797065065)

## Tag 工作流第 2 次尝试

发布负责人执行 `gh run rerun 47248917618 --failed`，保留原 tag、源提交和同一运行。`gh api --method GET repos/HaroldZ32/VEdit/actions/runs/47248917618/attempts/2/jobs` 返回七项成功。来源、Slang、Scala、Rust/C ABI 和 Qt6 复用该运行第 1 次尝试的成功结果，API 时间戳一致；重新运行的打包和发布作业均检出 `53e03bf4a3fb666e8846801823e679e7c27bd698`。[第 2 次尝试](https://github.com/HaroldZ32/VEdit/actions/runs/47248917618/attempts/2) · [打包作业](https://github.com/HaroldZ32/VEdit/actions/runs/47248917618/job/144779384530) · [发布作业](https://github.com/HaroldZ32/VEdit/actions/runs/47248917618/job/144785614144)

用 `gh api --allow-escape-sequences repos/HaroldZ32/VEdit/actions/artifacts/15805680492/zip` 取得重试日志；ZIP 的 SHA-256 为 `221a1d31c6f61d037308ba5f3c4cfec2e98d1ecccba720ac2eb293ff423f04a5`，与 Actions API 一致。`unzip -p … package/70-centos7-probe.log` 显示同项 `CHECK save.shortcut.runtime-unguarded-turn-keeps-duplicate PASS bindings=2`、`APP-SHELL-SELFTEST ok=1 checks=325 failures=0`、`centos7_smoke_exit=0`。F2 隔离也通过。[重试日志制品](https://github.com/HaroldZ32/VEdit/actions/runs/47248917618/artifacts/15805680492)

## 制品、草稿与公开附件

`gh api --method GET repos/HaroldZ32/VEdit/actions/runs/47248917618/artifacts` 确认三个包及清单均为带发布 SHA 和 `-2` 后缀的同次重试制品。`gh api --allow-escape-sequences repos/HaroldZ32/VEdit/actions/jobs/144785614144/logs` 记录发布作业按下表的制品 ID 下载，重新核对传输的 `SHA256SUMS`、四个文件名、大小和哈希，草稿的四项附件比对通过后才公开。流程记录了草稿比对成功。独立复核通过 `diff -u` 核对打包日志制品内 `package/81-release-assets.tsv`、发布作业重新输出的 TSV、匿名公开 Release API 三处元数据，四项完全一致。另从 Actions 下载清单 ZIP `15804875762`，ZIP 哈希与 Actions API 匹配，解包得到的 `SHA256SUMS` 与匿名下载的 `SHA256SUMS` 字节一致。[Release API](https://api.github.com/repos/HaroldZ32/VEdit/releases/tags/v0.6.2) · [发布作业证据](https://github.com/HaroldZ32/VEdit/actions/runs/47248917618/job/144785614144)

| 公开下载 | Actions 制品 ID | 公开附件 ID | 字节数 | 打包、草稿和公开 API 一致的载荷 SHA-256 |
| --- | --- | --- | ---: | --- |
| [VEdit-0.6.2-x86_64.AppImage](https://github.com/HaroldZ32/VEdit/releases/download/v0.6.2/VEdit-0.6.2-x86_64.AppImage) | 15805065588 | 830212555 | 1077819896 | `25ef1648efc57a30a390c258b2a9d889f8407cd3aa4b6c630fd5c67ac17de85c` |
| [vedit-0.6.2-linux-x86_64.tar.gz](https://github.com/HaroldZ32/VEdit/releases/download/v0.6.2/vedit-0.6.2-linux-x86_64.tar.gz) | 15805600547 | 830212550 | 1618119309 | `cb436797c62cd7c4a8955a7c0998611a775e9ff60c4825161dea19547744d60b` |
| [VEdit-0.6.2-x86_64.run](https://github.com/HaroldZ32/VEdit/releases/download/v0.6.2/VEdit-0.6.2-x86_64.run) | 15805130660 | 830212544 | 1618120608 | `90391a59bbb10063a16c1d84dd1fd453e097f01d8e6821e08ffbc4383f7abc5f` |
| [SHA256SUMS](https://github.com/HaroldZ32/VEdit/releases/download/v0.6.2/SHA256SUMS) | 15804875762 | 830212552 | 281 | `ed678a28d6868846826e740e647abad85b0df6ddd01ae84dbad42a56433adef4` |

公开 Release ID 为 `468636312`，UTC 发布时间为 `2026-12-04T03:08:46Z`，`draft=false`、`prerelease=false`，目标为 PR #50 的 `main` 合并提交。公开发布页及展开附件页均返回 HTTP 200，附件页列出上述四条下载链接。`releases/latest` 最终访问 `v0.6.2`。公开 API 的发行说明与 `docs/releases/0.6.2.md` 一致，页面显示版本标题和版本手册链接。[发布页](https://github.com/HaroldZ32/VEdit/releases/tag/v0.6.2) · [附件列表](https://github.com/HaroldZ32/VEdit/releases/expanded_assets/v0.6.2)

## 匿名下载复验

对上表四个 URL 使用 `curl -q --fail --silent --show-error --location --proto '=https' --proto-redir '=https'` 下载，未提供账户、令牌或 cookie。四个请求最终均为 HTTP 200，curl 接收字节数和 `stat -c '%s'` 均与表格一致。逐个将 `sha256sum` 与公开 API 的 `digest` 核对，再在下载目录执行 `sha256sum --check --strict SHA256SUMS`，退出码为 0。

```text
VEdit-0.6.2-x86_64.AppImage: OK
VEdit-0.6.2-x86_64.run: OK
vedit-0.6.2-linux-x86_64.tar.gz: OK
```

包、清单和日志下载保存在冻结 checkout 内被 Git 忽略的 `target/release-v0.6.2-public-review/`。本次验收复核公开下载的字节与发布工作流的来源；运行能力以托管作业实际覆盖为准。CentOS 7 容器检验 glibc 2.17 用户空间并使用 runner 的内核，原生 Wayland 和 CentOS 7 的 3.10 内核仍需独立验证。

## 公开文档与截图

匿名 `curl -q --fail --silent --show-error --location` 打开默认分支首页、用户手册、版本说明及 tag 上的手册，全部返回 HTTP 200。用 `cmp` 比对默认分支的原始 README、手册、版本说明与冻结 checkout，内容一致；tag 手册与默认分支手册一致。解析匿名页面 HTML，确认 README 有发布页、最新版、手册与版本说明链接，手册安装锚点存在，版本说明指向 `v0.6.2` 手册。[首页](https://github.com/HaroldZ32/VEdit) · [默认分支手册](https://github.com/HaroldZ32/VEdit/blob/main/docs/USER_GUIDE.md) · [版本说明](https://github.com/HaroldZ32/VEdit/blob/main/docs/releases/0.6.2.md) · [tag 用户手册](https://github.com/HaroldZ32/VEdit/blob/v0.6.2/docs/USER_GUIDE.md)

按 GitHub 首页实际 `<img src>` 匿名下载 PNG，返回 HTTP 200、188606 字节，`file` 识别为 1440×900 PNG，`cmp` 与冻结截图一致，`sha256sum` 为 `16080eacaffae1ae254d1ae40ad704214dd5b6d28ae2eb22a5ef19f2aa0ab87e`。人工打开图片，确认完整工作台包含左侧带 `sources.f` 的工程面板与五个页签、中央 `top.sv`、右侧模块实例 `u0`、`u1`、`io0` 及端口和大纲。README 的替代文本明确标注截图取自 0.6.0。[首页实际图片](https://github.com/HaroldZ32/VEdit/raw/main/docs/images/vedit-workbench.png)
