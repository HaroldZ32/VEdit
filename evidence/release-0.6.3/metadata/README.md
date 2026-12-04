# VEdit 0.6.3 release metadata checks

Checks ran in `release/0.6.3` with the metadata and documentation changes present in the working tree. The release base was `759514006a9e02ca9aa010bafb72ec59f517f812` and the previous public tag was `v0.6.2` at `53e03bf4a3fb666e8846801823e679e7c27bd698`. PR #51 synced the previous release. PR #52 supplied the implementation and build changes described in the [0.6.3 release notes](../../../docs/releases/0.6.3.md). [PR #52](https://github.com/HaroldZ32/VEdit/pull/52)

| Check | Observed result |
| --- | --- |
| `bash scripts/ci-qt6.sh version` | Exit 0, printed `0.6.3`. |
| `bash build/gates/docs.sh` | Exit 0, all four required documents present and current release references match `0.6.3`. |
| Python 3 `tomllib` and text checks | Workspace version, 11 Cargo lock entries, 11 crate inventory rows, both CMake project versions and the Qt application version agree. The smoke target derives its version from `PROJECT_VERSION`. The third-party lock entries match the release base. The release notes link to the `v0.6.3` manual. |
| `git grep -nF '0.6.2' -- . ':(exclude)evidence/**' ':(exclude)docs/releases/**'` | Exit 1 with no matching current tracked files. |
| `git diff --check` | Exit 0 for the working-tree changes to tracked files. |

The README image continues to identify the workbench shown as VEdit 0.6.0. These metadata checks did not build or launch the candidate. Product CLI output, the About dialog, visual comparison and package acceptance require candidate evidence.
