#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
# ─── How to run ───
# Use `python3 /svnqa/independent/link-probe.py` inside the pinned image.
# Run from the shared build directory with that directory mounted read-only.
# ──────────────────
from __future__ import annotations

import shlex
import subprocess
from pathlib import Path


def main() -> None:
    scratch = Path(__file__).resolve().parent
    artifact = scratch / "probe.o"
    compile_line, link_line = (scratch / "build.commands").read_text(encoding="utf-8").splitlines()
    compile_args = shlex.split(compile_line)
    for option, destination in {
        "-c": scratch / "svn_workbench_selftest.cpp",
        "-o": artifact,
        "-MT": artifact,
        "-MF": artifact.with_suffix(".o.d"),
    }.items():
        compile_args[compile_args.index(option) + 1] = str(destination)
    link_args = shlex.split(link_line)[2:-2]
    link_args[link_args.index("-o") + 1] = str(scratch / "vedit-svn-qa")
    for index, entry in enumerate(link_args):
        if entry.endswith("/svn_workbench_selftest.cpp.o"):
            link_args[index] = str(artifact)
        elif entry.startswith("-Wl,--dependency-file="):
            link_args[index] = f"-Wl,--dependency-file={scratch / 'link.d'}"
    subprocess.run(compile_args, check=True)
    subprocess.run(link_args, check=True)


if __name__ == "__main__":
    main()
