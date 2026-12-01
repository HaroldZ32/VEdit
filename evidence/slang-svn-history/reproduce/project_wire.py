#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
# ─── How to run ───
# timeout --kill-after=2s 25s python3 -B project_wire.py SERVER ROOT queued
# ROOT is a generated project directory. Use 'standalone' for the standalone directory.
# ──────────────────
from __future__ import annotations

import json
import os
import queue
import subprocess
import sys
import tempfile
import time
from pathlib import Path
from threading import Thread
from typing import BinaryIO

from wire import Json, frame


def responses(stream: BinaryIO, inbox: queue.Queue[tuple[int, int, bool]]) -> None:
    while packet := frame(stream):
        stamp = time.monotonic_ns()
        _, payload = packet
        # Replies have an ID in the envelope. Skip the large notifications.
        if b'"id":' not in payload[:120]:
            continue
        message: Json = json.loads(payload)
        if isinstance(message, dict) and isinstance(request_id := message.get("id"), int):
            if "result" in message or "error" in message:
                inbox.put((stamp, request_id, "error" in message))


def send(stream: BinaryIO, method: str, params: Json, request_id: int | None = None) -> int:
    message = {"jsonrpc": "2.0", "method": method, "params": params}
    if request_id is not None:
        message["id"] = request_id
    data = json.dumps(message, separators=(",", ":")).encode()
    stamp = time.monotonic_ns()
    stream.write(f"Content-Length: {len(data)}\r\n\r\n".encode() + data)
    stream.flush()
    return stamp


def wait_reply(inbox: queue.Queue[tuple[int, int, bool]], request_id: int, start: int, seconds: int) -> None:
    deadline = start + seconds * 1_000_000_000
    while (remaining := (deadline - time.monotonic_ns()) / 1e9) > 0:
        try:
            stamp, received_id, error = inbox.get(timeout=remaining)
        except queue.Empty:
            break
        if received_id == request_id:
            print(f"id={request_id} response_ms={(stamp - start) / 1e6:.1f} error={error}", flush=True)
            if error:
                raise SystemExit(2)
            return
    print(f"id={request_id} timeout_ms={seconds * 1000}", flush=True)
    raise SystemExit(8)


def probe(server: Path, root: Path, mode: str) -> None:
    if mode == "standalone":
        inputs = [root / "active.sv"]
    else:
        entries = (root / "project.f").read_text(encoding="utf-8").splitlines()
        inputs = [root / entry for entry in entries if entry.endswith(".sv")]
    active = inputs[0]
    documents = inputs if mode in {"all", "queued"} else [active]
    print(f"mode={mode} document_opens={len(documents)}", flush=True)
    inbox: queue.Queue[tuple[int, int, bool]] = queue.Queue()
    # The upstream server consults HOME during initialization.
    with tempfile.TemporaryDirectory(prefix="vedit-wire-home-") as home:
        with subprocess.Popen([server], cwd=root, env={**os.environ, "HOME": home},
                              stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL) as child:
            if child.stdin is None or child.stdout is None:
                raise RuntimeError("missing language-server pipe")
            Thread(target=responses, args=(child.stdout, inbox), daemon=True).start()
            try:
                start = send(child.stdin, "initialize", {"processId": None, "rootUri": root.as_uri(), "capabilities": {}}, 1)
                wait_reply(inbox, 1, start, 10)
                send(child.stdin, "initialized", {})
                command = {"command": "slang.setBuildFile", "arguments": [str(root / "project.f")]}
                if mode in {"one", "all"}:
                    start = send(child.stdin, "workspace/executeCommand", command, 2)
                    wait_reply(inbox, 2, start, 15)
                opened = time.monotonic_ns()
                for path in documents:
                    send(child.stdin, "textDocument/didOpen", {"textDocument": {
                        "uri": path.as_uri(), "languageId": "systemverilog", "version": 1,
                        "text": path.read_text(encoding="utf-8"),
                    }})
                print(f"didOpen_send_ms={(time.monotonic_ns() - opened) / 1e6:.1f}", flush=True)
                if mode == "queued":
                    send(child.stdin, "workspace/executeCommand", command, 2)
                start = send(child.stdin, "textDocument/documentSymbol", {"textDocument": {"uri": active.as_uri()}}, 3)
                wait_reply(inbox, 3, start, 15)
            finally:
                child.terminate()
                try:
                    child.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    child.kill()
                    child.wait()


def main() -> None:
    if len(sys.argv) != 4 or sys.argv[3] not in {"one", "all", "queued", "standalone"}:
        raise SystemExit("usage: project_wire.py SERVER ROOT one|all|queued|standalone")
    probe(Path(sys.argv[1]).resolve(strict=True), Path(sys.argv[2]).resolve(strict=True), sys.argv[3])


if __name__ == "__main__":
    main()
