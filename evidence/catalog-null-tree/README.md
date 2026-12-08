# Catalog retry after Slang reports a null syntax tree

The reported Module Tree message records a bundled Slang CLI exit of 1 with no AST JSON. The module catalog and its dependent scope become unavailable. The failure path does not remove the selected project or its imported filelists. Both tested AppImages contain the same Slang CLI and server, and the catalog producer and project model sources match between their commits. [Pinned tool parity](pinned-tool-parity.txt)

## Pinned compiler mechanism

In Slang `42710c788ce76cd08ce2080773e0b8286c428a05`, `SourceLoader::loadAndParseSources` pre-sizes the threaded result vector. A detached worker that throws can leave its slot unassigned. The thread pool catches the exception, and the default load result is a null `shared_ptr<SyntaxTree>`. The driver submits that entry to `Compilation::addSyntaxTree`, which throws `tree cannot be null`. The CLI entry point prints the `internal compiler error` prefix and exits before AST serialization. The server fork includes the same null guard, but the reported no-AST message identifies the catalog CLI invocation. [Source loader](https://github.com/MikePopoloski/slang/blob/42710c788ce76cd08ce2080773e0b8286c428a05/source/driver/SourceLoader.cpp#L297) · [Detached worker](https://github.com/MikePopoloski/slang/blob/42710c788ce76cd08ce2080773e0b8286c428a05/external/BS_thread_pool.hpp#L2325) · [Null check](https://github.com/MikePopoloski/slang/blob/42710c788ce76cd08ce2080773e0b8286c428a05/source/ast/Compilation.cpp#L167) · [CLI exception handler](https://github.com/MikePopoloski/slang/blob/42710c788ce76cd08ce2080773e0b8286c428a05/tools/driver/slang_main.cpp#L364)

The worker exception that occurred on the reporter’s machine remains unknown. The synthetic failure test emits the observed exit and stderr, which verifies recovery behavior independently of the unknown input trigger.

## Product behavior

Only the module catalog retries the exact null-tree internal error on a nonzero exit with missing or empty AST output. It retries the same compilation mode with `--threads 1` against the original deadline and cancellation flag. The retry writes to a separate AST path. A failed serial attempt cannot replace a partial catalog or be presented as success. Its actionable diagnostic is placed first in the status line, with the parallel and serial stderr retained. The existing independent and ordered fallback order remains intact. [Catalog runner](../../crates/vd-deeplint/src/hierarchy.rs) · [Catalog regression](../../crates/vd-deeplint/tests/catalog.rs)

## Verification

- The pre-fix fake-tool run failed at the expected missing retry. The passing regression covers independent recovery, ordered recovery, ordinary errors, existing AST output, an unchanged normal invocation and a failed serial attempt with a misleading AST file. [Red log](catalog-red.log) · [Final regression](catalog-final.log)
- The catalog and hierarchy suites passed with 72 tests and three pre-existing ignored catalog cases. Scoped formatting and strict `vd-deeplint` Clippy passed. [Test suites](catalog-hierarchy-suite.log) · [Clippy](clippy.log)
- Each exact packaged Slang binary ran the same synthetic 13-source design in its default mode and with `--threads 1`. All four native CLI invocations produced the same root and twelve child instances. [Packaged compiler parity](pinned-tool-parity.txt)
