# Independent native AppImage review

**PASS for the synthetic fixtures on the exact `4a451ab` package.** The final native Outline resolves both the independent guarded module and the two ordered-only aliases in the same unsaved buffer. Slang reports the three invalid ports and still reports the genuinely missing module. The saved-file and shared-owner cases that blocked the preceding candidate also pass. The original user project and its reported 5,383 MiB AST were unavailable.

| Native AppImage | Source commit | AppImage SHA-256 |
| --- | --- | --- |
| Official v0.7.0 | `495a1cc3dc277815d8f7d8d0b90284a0693105d6` | `7cf9280f52c8dd4482f4ff9f42ee4dbc95302d7c5bd3381a5568de146aac7974` |
| Previous `f9744b2` package | `f9744b23c5702db14b85648327210b1232d05b19` | `55eb8eb22ffcc1c0877df3917f34564eeb8f168928fc553111e09b4a6c8a10cf` |
| Final `VEdit-realtime-module-4a451ab-x86_64.AppImage` | `4a451ab220ce4bf13d90d6b37b451e571f01eb02` | `da770e1d86ec040ef708762c1d1b5671bb7afc4741d36fe806f69b6d56f86689` |

The official and final AppImages match their checksum manifests. The final extracted `bin/vd-app` hashes to `2c6856b050e1d50ed3f8ccbd8a6f580774e78874c076a84c10507931c54b9d6a` and the packaged `vedit_zh_CN.qm` hashes to `a1e2e3b1d8f4617812fc067da8a2693b667b54aef39ba89a17325b52502eb8fe`. Runs used xcb/Xvfb, fresh XDG profiles, each AppImage's launcher, and bundled Slang and slang-server. Each final run exited 0. Saved HDL SHA-256 values matched before and after every edit. [Official release](https://github.com/HaroldZ32/VEdit/releases/tag/v0.7.0) and [final runtime receipt](native-receipt.txt).

## Identical unsaved edit across three packages

All three packages opened the same nested `.f` and the same saved `rtl/qa_top.sv`. The editor then received `edits/mixed_aliases.sv` without writing the buffer to disk. `ordered_child` and `ordered_leaf` are both declared by an include from imported `rtl/ordered_payload.sv`, whose basename differs from either module. The guard and the ordered aliases need different macro scopes. The independent catalog in the final package remains at 3 modules across 5 primary source files.

| Reference | Official v0.7.0 | Previous `f9744b2` | Final `4a451ab` |
| --- | --- | --- | --- |
| `guard_child` | Unknown module at `2:3` | Invalid `bad_guard` at `2:31` | Invalid `bad_guard` at `2:31` |
| `ordered_child` | Invalid `bad_order` at `3:33` | Unknown module at `3:3` | Invalid `bad_order` at `3:33` |
| `ordered_leaf` | Invalid `bad_leaf` at `4:31` | Unknown module at `4:3` | Invalid `bad_leaf` at `4:31` |
| `missing_child` | Unknown module at `5:3` | Unknown module at `5:3` | Unknown module at `5:3` |

[v0.7.0 native Outline](v0.7.0-mixed.png), [f9744b2 native Outline](f9744b2-mixed.png), and [4a451ab native Outline](4a451ab-mixed.png).

## Saved-file and scope controls

- Directly opening the saved conditional instance reports `bad_saved` at `3:33`. Editing only that port name gives `bad_after` at `3:33`. Opening the saved mixed design reports only the true unknown `missing_child` at `4:3`. Adding bad ports to the same two existing instances adds the two expected port errors. [Saved ordered diagnostic](4a451ab-saved-ordered.png) and [edited saved mixed diagnostic](4a451ab-saved-mixed.png).
- The shared-owner edit resolves an independent module and two ordered-only aliases from the same imported source. Four expected invalid ports and one truly unknown module are visible. In a separate scope control, `decoy_child.sv` appears in the Files tree outside the expanded list and declared libraries. Its type stays unknown while the imported non-stem type reports its invalid port. Both explicit `-v` module aliases still give named invalid-port errors. [Shared owner](4a451ab-shared-owner.png) and [visible out-of-scope file](4a451ab-scope.png).
- The parameterized saved parent reports `bad_saved` at `3:35` on open and `bad_after` at `3:35` after the rename. Its saved project driver disables that branch during whole-project elaboration. The clean independent catalog stays at 4 modules across 6 files. [Runtime receipt](native-receipt.txt)

## Existing macro scope, scale and navigation

The earlier guarded fixture retains 20 modules across 19 sources. Opening the parent from the tree and changing the two existing named ports reports `qa_missing_left` at `2:34` and `qa_missing_right` at `3:34`. The ordered-only and mixed compact edits report `bad_order`, so the cross-file macro compatibility path remains active. [Guarded native Outline](4a451ab-guarded.png) and [final mixed Outline](4a451ab-mixed.png).

Both the 36-lane and 145-lane nested-filelist fixtures imported 1,178 sources and returned 1,179 modules. Native sampling observed the expected 640,878,388-byte and 2,512,520,636-byte catalog ASTs. `Go to Instantiation` on `qa_nested_0532` opened `rtl/nested/qa_nested_0265.sv:6:18`, 18 instance edges below the root. The populated Module Tree displays instance `u_plain` under `Module` and type `plain_child` under `Module Name`. Its `qa_top.sv:2:15` source-site filter still finds that instance. [Runtime receipt](native-receipt.txt), [deep instance](4a451ab-deep-instance.png), and [two-column source-site filter](4a451ab-module-tree.png).

## Reproduce

Run `bash generate.sh /path/to/new-fixture v` from this directory. Open `top.f` in each AppImage and accept **Import**. Open `rtl/qa_top.sv` from **Files**, replace the buffer with `edits/mixed_aliases.sv`, and inspect **Outline** without saving. Repeat with `edits/ordered.sv`, `edits/guard.sv`, `edits/scope.sv`, or `edits/library_aliases.sv` to isolate each control. Compare `sha256sum rtl/qa_top.sv` before and after using the same fixture working directory. [Compact fixture generator](generate.sh)

For the saved variants, run `bash generate-saved.sh /path/to/new-fixture ordered`, with `mixed` or `param` as the other choices. Inspect Outline immediately after opening the saved `rtl/qa_top.sv`, then replace the buffer with `edits/existing_reference.sv` and compare. To reproduce the shared-owner case, append `module stable_sibling(input logic a); endmodule` to the compact fixture's `rtl/ordered_payload.sv` before importing it. Add `stable_sibling u_sibling(.a(a), .bad_sibling(a));` to the edited buffer alongside the ordered aliases. [Saved fixture generator](generate-saved.sh)

The nested scale fixture recipe and its graph oracle are in the prior review directory. [Nested catalog fixture](../../large-catalog-parity/review/README.md)
