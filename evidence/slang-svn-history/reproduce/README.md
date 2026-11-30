# Reproduce the Slang native load tests

These helpers generate the synthetic workload from the PR and exercise a supplied VEdit Qt binary with a real slang-server. A fresh checkout needs Python 3.11+, Bash, GNU `timeout`, `realpath`, `mktemp`, and `sha256sum`, plus a runnable VEdit Qt app, the selected `slang-server`, and the separate `slang` compiler used to build the module catalog. The scripts use only Python's standard library. Obtain or build the binaries using the [pinned environment](../environment/README.md) and [VEdit build guide](../../../docs/BUILD.md). An older app can be measured by passing its binary and runtime dependencies in place of the current ones.

## Generate and run

From the checkout root, set `app`, `server` and `slang` to the binaries accessible in your runtime. The examples also work from `/vedit-build` in `vedit-qt6-build:local`. In that container, use `work=$(mktemp -d /qa/work.XXXXXX)` so the relay can execute from the configured scratch mount.

```sh
repro="$PWD/evidence/slang-svn-history/reproduce"
work=$(mktemp -d)
app="$PWD/target/qt6-build/src/app/vedit-app"
server="$PWD/packaging/runtime/out/slang-server-cache/extract/slang-server"
slang="$PWD/build/slang/out/slang"

python3 -B "$repro/workload.py" "$work/threshold" 7417 65 10500 60
bash "$repro/run-native.sh" "$app" "$server" "$slang" "$work/threshold" standalone 13000 "$work/runs"
bash "$repro/run-native.sh" "$app" "$server" "$slang" "$work/threshold" project 38000 "$work/runs"
VEDIT_REPRO_DIRECT=1 bash "$repro/run-native.sh" "$app" "$server" "$slang" "$work/threshold" project 38000 "$work/runs"
```

The generator requires a new fixture root. Generate it in the same environment and at the same absolute path the app will use. It writes 7,417 unrelated HDL files with 60 declarations each and a standalone editor target with two sibling files. The linked project has 65 filelist inputs. Its 62 generated children each contain 10,500 declarations. The filelist selects an include and `PROBE_WIDTH=8`, and intentionally excludes the decoy definition of `genuinely_missing`. The smaller baseline variant uses `7417 65 9000 60`. For a fast control use `4 3 20 1` and holds of 3,000 ms for standalone and 5,000 ms for project.

The runner defaults to offscreen Qt. It makes fresh app state, HOME and XDG directories for every invocation, selects Slang, and gives the process the hold time plus eight seconds to exit. `VEDIT_REPRO_MARGIN_S` changes that extra time. In relay mode it prints one section per language-server session. Startup may launch a transient session before the filelist is adopted. Compare the settled project section, which shows the subsequent build-configuration round trip. `VEDIT_REPRO_DIRECT=1` invokes the supplied server directly to measure process exit without the relay. A runner exit of 124 is the outer timeout. Exit 2 after a clean app exit means no wire session was observed. That can happen if the binary cannot use the selected server.

The relay forwards each LSP frame unchanged. It records known method names, timing, message size, the number of diagnostics, reply counts, and a flag for the synthetic missing-module diagnostic. It never writes frame bodies, file paths, source text, symbol names, diagnostic messages, or credentials. App stdout and stderr are discarded. Each run's `wire.jsonl` is under the printed run directory. To summarize it again, run `python3 -B "$repro/wire.py" summary "$work/runs/<run>/wire.jsonl"`.

For comparison with the original measurements, use the pinned Qt container with the checkout read-only and scratch writable and executable. The original resource budget was two CPUs, 3 GiB memory, and 256 PIDs. For example, enter with the following command, choose `work=/qa/work` or use `mktemp -d /qa/work.XXXXXX`, then run the commands above with that scratch path. A frozen app outside the checkout can be mounted read-only at a path you choose.

```sh
docker run --rm --init --network none --cpus 2 --memory 3g --pids-limit 256 -it \
  --mount "type=bind,source=$PWD,destination=/vedit-build,readonly" \
  --tmpfs /qa:rw,exec,mode=1777 -w /vedit-build vedit-qt6-build:local bash
```

## Replay the server-side queue

This direct probe sends the old 65-open burst before configuring the build and requesting `documentSymbol`. It drives the real server without VEdit. Exit 8 means an LSP reply missed its deadline. Exit 124 means the outer command timed out. The observed threshold depends on the machine and the CPU limit.

```sh
timeout --kill-after=2s 25s python3 -B "$repro/project_wire.py" "$server" "$work/threshold/project" queued
```

Use `one` or `all` in place of `queued` to acknowledge the build before opening one or all inputs. Pass `"$work/threshold/standalone" standalone` for the unscoped standalone initialization control. The probe prints timings and errors as booleans. It discards server stderr and does not persist protocol bodies.

## Reproducer check

Ran the small relay controls, a direct standalone control, and the three-input raw queue replay in a network-disabled container with executable temporary scratch. All four exited 0. The app was built at `635539f5edea171f68060c0699a1df03d34d2711`, SHA-256 `d9b7bbbd12246cc9e3097387feacca67c534ee541b27cd52a4a864114c24a1e1`, with packaged slang-server SHA-256 `134f4d0b495bb271bf701b109346ee0b28a348da4388cc408e0b85c191b66459`. The relay saw one open and a nonempty outline in the standalone and settled project sessions, and the project emitted the expected missing-module diagnostic. The full-size fixture was generated and counted in this check. The timing results for its execution are in the [native QA record](../qa/integrated-51396557/README.md). [Smoke output](smoke.log)
