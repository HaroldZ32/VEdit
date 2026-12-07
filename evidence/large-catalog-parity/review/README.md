# Nested filelist catalog parity

The final AppImage at `f9744b23c5702db14b85648327210b1232d05b19` passed a native 1,178-file import from a 2.4 GiB catalog AST. It displayed 1,179 modules and opened the expected instance site 18 levels below the top. The previously failing guarded-child diagnostics and the ordered-macro control both produced the expected two port diagnostics. [Final AppImage, checksum and verification](f9744b2.md)

Both baseline applications imported the same 1,178 primary sources in the same order from a four-level nested `.f` fixture. They also passed the same include directory, late project define and separately declared `-v` library to the same Slang 12.1.0+0 binary. The PR #61 binary supplies `--single-unit` for this fixture's successful compile. That lets a macro in the first source suppress 533 declarations and their instance subtree. Both compiler invocations exited 0 and both catalogs printed the 256 MiB advisory. The fixture deliberately targets the reported 1,179 and 646 module counts. Its AST sizes are measured independently of those reported for the user's project.

| Fixture | VEdit build | Compiler exit | AST bytes | Modules | Instance edges |
| --- | --- | --- | ---: | ---: | ---: |
| 36 lanes per source | v0.6.1 | 0 | 640,878,388 | 1,179 | 1,178 |
| 36 lanes per source | Previous PR #61 AppImage source | 0 | 276,325,625 | 646 | 645 |
| 36 lanes per source | Final `f9744b2` Rust service | 0 | 640,878,388 | 1,179 | 1,178 |
| 145 lanes per source | v0.6.1 | 0 | 2,512,520,636 | 1,179 | 1,178 |
| 145 lanes per source | Previous PR #61 AppImage source | 0 | 1,084,094,516 | 646 | 645 |
| 145 lanes per source | Final `f9744b2` Rust service | 0 | 2,512,520,636 | 1,179 | 1,178 |

For the 36-lane fixture, the applications report 611 MiB and 263 MiB respectively. v0.6.1 adds its file-count advisory for passing 1,000 primary files. Slang reports zero errors and warnings in both clean runs. Independent checks compare filelist order, flags, module names and source owners, instance path and site per parent, and occurrence counts. In the full catalog `qa_nested_0265.sv:6:18` instantiates `qa_nested_0532`, 18 levels below `qa_core_0000`. PR #61 drops both modules even though both source paths were imported. Packaged Qt launches on Xvfb reproduce 1,179 versus 646 after clicking **Import**.

Baseline source identities are `b51ed893be10a5192402159cc3aa5f483e41003d` for v0.6.1 and `a90c6c819cec93a136ccbb708a44ddf01a3d6589` for the previous PR #61 package. Their AppImage SHA-256 values are `e5ed61fca95281540cbb577b5d5e2ae52c030ea5ec1d9bc98a53d587a2ddce7b` and `992f44e4a8a9ef0700677cb06e58be84caafeb1fe31e52f183db427e6d089f2e`. Both include Slang SHA-256 `63cb60a05f6ca57f648b8e2ef6de61ee0a3132c1c9d481f831dba52388832252`. [v0.6.1 release](https://github.com/HaroldZ32/VEdit/releases/tag/v0.6.1) · [PR #61](https://github.com/HaroldZ32/VEdit/pull/61)

## Reproduce

From this evidence directory, generate into new scratch paths. The arguments specify the number of modules in the shared and guarded groups, and the number of generated signal lanes per module. The shared count includes one declared library. The script writes the expected primary operand order, module owners, edges, and counts beside the sources.

```sh
bash generate.sh fixture-threshold 646 533 36 clean
bash generate.sh fixture-multi 646 533 145 clean
bash generate.sh fixture-mask 12 8 4 clean masked
bash generate.sh fixture-diagnostics 12 8 4 clean no-local-macro
bash generate.sh fixture-partial 12 8 4 partial
bash generate.sh fixture-both-error 12 8 4 both-error
bash generate-ordered-compat.sh fixture-ordered
```

Open `top.f` in each package and click **Import** from the prompt. Allow the module tree to finish in Auto and compare its catalog count. The `VEDIT_DEBUG=1` application output includes `module-tree: catalog ready`. If your default desktop has no available display, use an Xvfb session with `QT_QPA_PLATFORM=xcb`. For the 145-lane fixture reserve at least 6 GiB available RAM for Slang and at least 3 GiB for the transient AST. Run one scale trial at a time.

To control for the compiler invocation, run both modes on the flattened operand list. The independent run uses the default separate compilation units. The AST files remain disposable, and their byte counts can vary with their source path lengths.

```bash
cd fixture-threshold
mapfile -t sources < expected-files.txt
slang --ast-json independent.json --ast-json-source-info --show-parsed-files \
    -Iinclude -DQA_LATE_FLAG=1 --allow-lib-module-redef "${sources[@]}" -v library/qa_library.sv
slang --ast-json ordered.json --ast-json-source-info --show-parsed-files --single-unit \
    -Iinclude -DQA_LATE_FLAG=1 --allow-lib-module-redef "${sources[@]}" -v library/qa_library.sv
wc -c independent.json ordered.json
```

The mask fixture appends an explicit `+define+QA_LOCAL_GUARD=1` to the nested filelist. The 19 listed primary files still expand, and the expected catalog contains 12 modules and 11 edges. The separate ordered-compatibility fixture places an early macro definition in a source file and adds a required project define and include path from the deepest list after its two module operands. Select `qa_compat_top` and check `qa_compat_top.u_leaf`. An independent compile cannot resolve the child in this fixture. Ordered compilation resolves it and retains both definition files in the explicit top's reachable set.

The user's HDL, filelist, and reported 5,383 MiB AST were unavailable. These checks establish the behavior for the synthetic project.

[AppImage verification at 9c2bd38](9c2bd38.md) records the restored catalog and the guarded realtime diagnostics blocker.
