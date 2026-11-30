#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
# ─── How to run ───
# python3 workload.py NEW_ROOT DECOYS PROJECT_INPUTS DECLS_PER_CHILD DECLS_PER_DECOY
# ──────────────────
from __future__ import annotations

import json
import sys
from pathlib import Path


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def standalone(root: Path, decoys: int, signals: int) -> None:
    write(root / "active.sv", "module probe_active; probe_child u(); endmodule\n")
    write(root / "probe_child.sv", "module probe_child; endmodule\n")
    write(root / "second.sv", "module probe_second; logic okay; endmodule\n")
    declarations = "".join(f"  logic noise_{index};\n" for index in range(signals))
    for index in range(decoys):
        path = root / "vendor" / f"b{index // 100:03d}" / f"d{index:05d}.sv"
        write(path, f"module decoy_{index:05d};\n{declarations}endmodule\n")


def project(root: Path, state: Path, inputs: int, signals: int) -> None:
    write(root / "inc/cfg.svh", "`define PROBE_BUS [(`PROBE_WIDTH)-1:0]\n")
    write(root / "rtl/leaf.sv", "module probe_leaf; endmodule\n")
    write(root / "rtl/second.sv", "module probe_second; logic okay; endmodule\n")
    write(root / "external/decoy.sv", "module genuinely_missing; endmodule\n")
    paths = ["rtl/top.sv", "rtl/leaf.sv", "rtl/second.sv"]
    children = ["  probe_leaf leaf();\n", "  probe_second child_second();\n"]
    declarations = "".join(f"  logic signal_{index};\n" for index in range(signals))
    for index in range(inputs - len(paths)):
        name = f"p{index:03d}"
        relative = f"rtl/{name}.sv"
        write(root / relative, f"module {name};\n{declarations}endmodule\n")
        paths.append(relative)
        children.append(f"  {name} child_{index}();\n")
    top = '`include "cfg.svh"\nmodule probe_top;\n  logic `PROBE_BUS data_bus;\n'
    write(root / "rtl/top.sv", top + "".join(children) + "  genuinely_missing bad();\nendmodule\n")
    filelist = root / "project.f"
    write(filelist, "+incdir+inc\n+define+PROBE_WIDTH=8\n" + "\n".join(paths) + "\n")
    write(root / "vedit.toml", '[project]\nfilelists = ["project.f"]\n')
    write(state / "project-model.json", json.dumps({
        "version": 6, "projectRoot": str(root), "filelists": [str(filelist)], "filesStale": True,
    }) + "\n")


def main() -> None:
    if len(sys.argv) != 6:
        raise SystemExit("usage: workload.py NEW_ROOT DECOYS PROJECT_INPUTS DECLS_PER_CHILD DECLS_PER_DECOY")
    root = Path(sys.argv[1]).resolve()
    try:
        decoys, inputs, signals, decoy_signals = map(int, sys.argv[2:])
    except ValueError:
        raise SystemExit("fixture sizes must be integers") from None
    if not (0 <= decoys <= 7500 and 3 <= inputs <= 100 and 1 <= signals <= 12000 and 1 <= decoy_signals <= 200):
        raise SystemExit("ranges: decoys 0..7500, project inputs 3..100, child declarations 1..12000, decoy declarations 1..200")
    try:
        root.mkdir(parents=True)
    except FileExistsError:
        raise SystemExit("choose a new fixture root") from None
    standalone(root / "standalone", decoys, decoy_signals)
    project(root / "project", root / "project-state", inputs, signals)
    print(f"standalone_decoys={decoys} project_inputs={inputs} "
          f"declarations_per_generated_child={signals} declarations_per_decoy={decoy_signals}")


if __name__ == "__main__":
    main()
