# Standalone author template evidence

The checks used uncommitted changes in the plugin-system worktree based on `9bbe082240ffac77207744dc358810fa6564be52`. The template uses one `hello-panel` package with entrypoint `bin/plugin`. Its example logic calls the public methods through a Python standard-library helper. The SDK and template archives include the shared method catalog and checker.

| Check | Observed result | Evidence |
| --- | --- | --- |
| `bash scripts/package-plugin-sdk.sh 0.6.3-author-t5 OUTPUT` twice, with `cmp` and archive listings | Both builds produced byte-identical SDK and template archives. The template contained one manifest and executable. | [Standalone log](standalone.log) |
| `bash build.sh check` and the SDK's `check.py` against the extracted template | Both checks passed initialization, command and dock registration, fragmented UTF-8, coalesced events, dock update and show, and shutdown. | [Standalone log](standalone.log) |
| `VEDIT_PLUGIN_DEV_IMAGE=vedit-plugin-dev:t5-cached-native bash docker-test.sh --build-only` | The extracted template passed the same scenario in a network-disabled container using the local developer image. | [Standalone log](standalone.log) |
| `vedit-vepk pack`, `validate`, `inspect`, and `--root ROOT install` using the current local package tool | The schema 2 package installed into an isolated root with its declared executable entrypoint and original script bytes. | [Package CLI log](package-cli.log) |

The independent packaged-editor review owns the Xvfb GUI run against the integrated AppImage. Its template entry point is `bash docker-test.sh VEDIT_APPIMAGE_OR_APPDIR` from the extracted archive with a prepared local image.
