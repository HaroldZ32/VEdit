# Independent protocol peers

The two fixtures use the same stdio protocol and control definitions. The Python peer uses the standard library. The Rust peer uses `serde_json` and no VEdit libraries. Run the following from the project root with Python 3.10 or later and a stable Rust toolchain. The offline Rust build uses the dependencies in the fixture lockfile.

```sh
bash tests/plugin-protocol/stage.sh target/protocol-probe
for language in python rust; do
  python3 tests/plugin-protocol/check.py --full \
    --catalog protocol/v1.json --docs docs/PLUGIN_PROTOCOL.md \
    --peer "target/protocol-probe/protocol-$language/bin/plugin"
done
```

Staging expects a new output directory. Each staged peer can be packed with the normal `--vepk pack <plugin-dir> <package.vepk>` command. The staged `cargo/` directory is build scratch. The checker can also exercise a starter plugin's basic Show exchange by supplying its executable and omitting `--full`.

For packaged-editor checks, give each peer an absolute `VEDIT_PROTOCOL_TEST_TRACE` path and a separate plugin install root. The peer records the command, input, row-selection, editor and tool callbacks it handles. The Edit Fixture control expects `A😀B` on the first line. With `A` selected, it replaces the selection with `Z`, checks that a stale guarded edit returns `-32002`, replaces `😀` with `Ω`, and navigates to the start. Run Probe generates stdout and stderr. Run Long Probe generates output before waiting, so Stop Probe can cancel it.
