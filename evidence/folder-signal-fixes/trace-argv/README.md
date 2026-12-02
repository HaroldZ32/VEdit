# Signal-trace argument length

The real navigation hierarchy runner tried to pass the entire trace request through `execve`. The reproduction built 2,201 valid relative HDL paths totaling 2,219,833 bytes before options, then added a 143,367-byte unused macro definition. The Linux host reported `ARG_MAX=2097152` with 4,096-byte pages. The interpreter reported `Argument list too long (os error 7)` and the tracing compiler did not launch. The small control using the same design and tool settings completed. [Red test log](red.log)

After the fix, only a Linux argument-list rejection makes navigation retry through a temporary slang `-f` command file. `-f` uses the original project working directory. The file preserves ordered arguments and literal bytes under slang's command-file tokenizer and is removed after the child exits. The ordinary control passed `--top` directly. The large case had exactly one actual compiler invocation and produced the same elaborated instances. It resolved a library file through `-v`, a module search directory through `-y`, and the winning header from two ordered `-I` arguments. The test exercised spaces, apostrophes, double quotes, `#` and literal `$HOME` in source paths and macros, then checked driver and load source positions at `leaf lib.sv:3:10` and `leaf lib.sv:4:14`. [Green test log](green.log)

The first fallback also exposed slang's comma-separated parsing of the `-f` operand itself. With a comma and space in `TMPDIR`, slang split the path into two command files. The final fallback gives the temporary command file a private name under `/tmp` if its normal parent contains slang list or glob characters. The AST and dependencies stay in the configured temporary directory. The same regression passed with `TMPDIR` containing a comma and space. [Punctuated temporary directory log](green-punctuated-tmp.log) · [Slang 12.1 command-file implementation](https://github.com/MikePopoloski/slang/blob/42710c788ce76cd08ce2080773e0b8286c428a05/source/driver/Driver.cpp#L548) · [Slang 12.1 tokenizer](https://github.com/MikePopoloski/slang/blob/42710c788ce76cd08ce2080773e0b8286c428a05/source/util/CommandLine.cpp#L227)

## Re-run

From the task worktree, use the pinned slang 12.1 executable with SHA-256 `63cb60a05f6ca57f648b8e2ef6de61ee0a3132c1c9d481f831dba52388832252`. The host's `+stable` toolchain reported Rust and Cargo 1.99.0.

```sh
export CARGO_HOME="$PWD/target/cargo-home" CARGO_TARGET_DIR=target/trace-argv-rust
export VEDIT_SLANG="$PWD/build/slang/out/slang"
cargo +stable test --locked --offline -p vd-deeplint --test hierarchy \
  navigation_elaborates_a_command_line_larger_than_exec_allows -- --exact --nocapture
mkdir -p 'target/trace-argv-notes/tmp,space dir'
TMPDIR="$PWD/target/trace-argv-notes/tmp,space dir" \
  cargo +stable test --locked --offline -p vd-deeplint --test hierarchy \
  navigation_elaborates_a_command_line_larger_than_exec_allows -- --exact --nocapture
cargo +stable test --locked --offline -p vd-deeplint
cargo +stable clippy --locked --offline -p vd-deeplint --all-targets -- -D warnings
```

The complete deep-lint crate run passed 244 tests with four ignored. Strict Clippy passed. This exercise used the Rust navigation entry point with real slang. The broader Qt and FFI product checks are covered by the separate integration run. [Crate tests](deeplint-tests.log) · [Strict Clippy](clippy.log)
