#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
# ─── How to run ───
# Set VEDIT_REAL_SLANG and VEDIT_LSP_EVENTS to absolute paths.
# Use `python3 lsp_tap.py` in the pinned offline Qt image, through slang-tap.sh.
# ──────────────────
from __future__ import annotations

import json
import os
import subprocess
import sys
import threading
import time
from pathlib import Path
from typing import BinaryIO, Literal

Direction = Literal["client", "server"]


def metadata(payload: bytes, direction: Direction) -> bytes:
    message = json.loads(payload)
    params = message.get("params") or {}
    uri = (params.get("textDocument") or {}).get("uri") or params.get("uri") or ""
    root = params.get("rootUri") or ""
    result = message.get("result")
    diagnostics = params.get("diagnostics") or []
    result_items = result if isinstance(result, list) else [result] if isinstance(result, dict) else []
    destinations = [Path(loc).name for item in result_items[:8] if isinstance(item, dict)
                    and (loc := item.get("uri") or item.get("targetUri"))]
    symbols = [item["name"] for item in result_items[:8] if isinstance(item, dict) and "name" in item]
    event = {
        "pid": os.getpid(),
        "ns": time.monotonic_ns(),
        "direction": direction,
        "method": message.get("method"),
        "id": message.get("id"),
        "file": Path(uri).name,
        "root": "/".join(root.rstrip("/").split("/")[-3:]) if root else "",
        "bytes": len(payload),
        "result_count": len(result) if isinstance(result, list) else None,
        "diagnostic_count": len(diagnostics),
        "missing_symbol": any("genuinely_missing" in item.get("message", "") for item in diagnostics),
        "syntax_error": any("expected" in item.get("message", "").lower() for item in diagnostics),
        "position": params.get("position"),
        "destinations": destinations,
        "symbols": symbols,
        "error": "error" in message,
    }
    return (json.dumps(event, separators=(",", ":")) + "\n").encode()


def forward(source: BinaryIO, destination: BinaryIO, events: int, direction: Direction) -> None:
    while first := source.readline():
        headers = [first]
        while headers[-1] != b"\r\n":
            header = source.readline()
            if not header:
                raise EOFError("incomplete LSP header")
            headers.append(header)
        lengths = [line.split(b":", 1)[1] for line in headers if line.lower().startswith(b"content-length:")]
        if len(lengths) != 1:
            raise EOFError("missing or duplicated LSP content length")
        length = int(lengths[0].strip())
        payload = source.read(length)
        if len(payload) != length:
            raise EOFError("incomplete LSP body")
        os.write(events, metadata(payload, direction))
        destination.write(b"".join(headers))
        destination.write(payload)
        destination.flush()


def upload(pipe: BinaryIO, events: int) -> None:
    with pipe:
        try:
            forward(sys.stdin.buffer, pipe, events, "client")
        except BrokenPipeError:
            print("slang-tap: child closed its input", file=sys.stderr)


def main() -> None:
    executable = os.environ["VEDIT_REAL_SLANG"]
    args = [executable, *sys.argv[1:]]
    if "--version" in args or "--help" in args:
        os.execv(executable, args)
    with Path(os.environ["VEDIT_LSP_EVENTS"]).open("ab", buffering=0) as log:
        with subprocess.Popen(args, stdin=subprocess.PIPE, stdout=subprocess.PIPE) as child:
            if child.stdin is None or child.stdout is None:
                raise RuntimeError("slang-tap: process pipes missing")
            thread = threading.Thread(target=upload, args=(child.stdin, log.fileno()), daemon=True)
            thread.start()
            try:
                forward(child.stdout, sys.stdout.buffer, log.fileno(), "server")
            except BrokenPipeError:
                child.terminate()
            status = child.wait()
    raise SystemExit(status)


if __name__ == "__main__":
    main()
