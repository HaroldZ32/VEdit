# VEdit 0.6.0 公开发布核验

**通过。** 核验窗口为 2026-12-02T11:09:17Z 至 2026-12-02T11:09:42Z。公开正式发布 ID 为 `466182349`，发布时间为 2026-12-02T11:08:30Z。 [公开发布页](https://github.com/HaroldZ32/VEdit/releases/tag/v0.6.0)

Annotated tag 对象 `ac60b345dac4b22569b1a1cf62f938c64213a0e0` 指向合并提交 `f1f8e5222ba8671bb74481f6f47e089dac919512`。同一 tag push 的发布工作流第 1 次运行通过。 [tag 对象](https://api.github.com/repos/HaroldZ32/VEdit/git/tags/ac60b345dac4b22569b1a1cf62f938c64213a0e0) · [工作流](https://github.com/HaroldZ32/VEdit/actions/runs/46861038571/attempts/1)

默认分支 `main` 首页的实际 README 渲染含用户手册、本版本发布说明和最新版下载入口。各链接返回 HTTP 200，最新版入口和匿名 API 都指向该正式发布。公开发布正文、tag 提交中的说明和默认分支中的说明经 `cmp` 确认为逐字节一致，均为 4311 字节，SHA-256 为 `e7b3a9793c21d3cbacfc144d6451a177fffcfd840aadc33a24968744c83f44a2`。 [首页](https://github.com/HaroldZ32/VEdit) · [用户手册](https://github.com/HaroldZ32/VEdit/blob/main/docs/USER_GUIDE.md) · [发布说明](https://github.com/HaroldZ32/VEdit/blob/main/docs/releases/0.6.0.md)

从 README 渲染引用下载的工作台 PNG 为 188606 字节，SHA-256 `16080eacaffae1ae254d1ae40ad704214dd5b6d28ae2eb22a5ef19f2aa0ab87e`，与候选截图一致。 [线上图片](https://github.com/HaroldZ32/VEdit/raw/main/docs/images/vedit-workbench.png)

发布任务使用的 Actions manifest ZIP 为 322 字节，SHA-256 `db8a1232f80a3d7bb5d7a2902a4f29cbb78975bde908e3816e7eccf16380011e`，与 API 元数据一致。解包的清单和匿名下载的公开 `SHA256SUMS` 经 `cmp` 确认为逐字节一致，均为 281 字节，SHA-256 `f12ed9e9e579c5466284a1e9029f1128e1e014f60cc5944725096281cec8d0b7`。清单的三条记录与公开附件 API 的名称和摘要一致。三个大包的原始字节由独立下载车道核验。 [Actions artifact](https://github.com/HaroldZ32/VEdit/actions/runs/46861038571/artifacts/15597515642) · [公开清单](https://github.com/HaroldZ32/VEdit/releases/download/v0.6.0/SHA256SUMS)

```text
cec2b64549609e9aacdde39e4b969f9979c1ca7292dbe5d37cc373ac644c53f7  VEdit-0.6.0-x86_64.AppImage
6bbf527645d7e5a94c8d10bf079ccbd974fcc7d81dc8dc795c75ede770b8578d  VEdit-0.6.0-x86_64.run
9142c124a65c00fa4e4733b914d0c734e41b8b18cf7cf50354a7634dad2c8c51  vedit-0.6.0-linux-x86_64.tar.gz
```

## 公开附件下载复核

从公开版本下载全部四个附件。三个 Linux 包均通过 `sha256sum --check --strict SHA256SUMS`，下表中的字节数与 SHA-256 均与 GitHub 返回的附件记录一致。

| 文件 | 字节数 | SHA-256 |
| --- | ---: | --- |
| [SHA256SUMS](https://github.com/HaroldZ32/VEdit/releases/download/v0.6.0/SHA256SUMS) | 281 | `f12ed9e9e579c5466284a1e9029f1128e1e014f60cc5944725096281cec8d0b7` |
| [VEdit-0.6.0-x86_64.AppImage](https://github.com/HaroldZ32/VEdit/releases/download/v0.6.0/VEdit-0.6.0-x86_64.AppImage) | 1078479352 | `cec2b64549609e9aacdde39e4b969f9979c1ca7292dbe5d37cc373ac644c53f7` |
| [VEdit-0.6.0-x86_64.run](https://github.com/HaroldZ32/VEdit/releases/download/v0.6.0/VEdit-0.6.0-x86_64.run) | 1618744480 | `6bbf527645d7e5a94c8d10bf079ccbd974fcc7d81dc8dc795c75ede770b8578d` |
| [vedit-0.6.0-linux-x86_64.tar.gz](https://github.com/HaroldZ32/VEdit/releases/download/v0.6.0/vedit-0.6.0-linux-x86_64.tar.gz) | 1618743181 | `9142c124a65c00fa4e4733b914d0c734e41b8b18cf7cf50354a7634dad2c8c51` |
