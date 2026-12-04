#!/usr/bin/env python3
from __future__ import annotations

import json
import queue
import subprocess
import sys
from pathlib import Path
from threading import Thread
from typing import BinaryIO, TypedDict

from project_wire import send
from wire import frame


class Observation(TypedDict):
    active_missing: bool
    other_unknown: list[str]
    semicolon: bool


def receive(stream: BinaryIO, active_uri: str, replies: queue.Queue[int], active_rows: queue.Queue[Observation]) -> None:
    while packet := frame(stream):
        _, payload = packet
        message = json.loads(payload)
        if "id" in message and ("result" in message or "error" in message):
            replies.put(message["id"] if "error" not in message else -message["id"])
        if message.get("method") != "textDocument/publishDiagnostics":
            continue
        params = message.get("params", {})
        if params.get("uri") != active_uri:
            continue
        descriptions = [row.get("message", "") for row in params.get("diagnostics", [])]
        active_rows.put({
            "active_missing": any("true_missing_active_d394" in text for text in descriptions),
            "other_unknown": [text for text in descriptions if "unknown module" in text and "true_missing_active_d394" not in text],
            "semicolon": any("expected ';'" in text for text in descriptions),
        })


def main(server: Path, root: Path, context: Path) -> int:
    active = root / "rtl" / "active.sv"
    active_uri = active.as_uri()
    input_text = active.read_text(encoding="utf-8")
    replies: queue.Queue[int] = queue.Queue()
    active_rows: queue.Queue[Observation] = queue.Queue()
    with subprocess.Popen([server], cwd=root, stdin=subprocess.PIPE, stdout=subprocess.PIPE) as child:
        if child.stdin is None or child.stdout is None:
            return 2
        worker = Thread(target=receive, args=(child.stdout, active_uri, replies, active_rows), daemon=True)
        worker.start()
        try:
            send(child.stdin, "initialize", {"processId": None, "rootUri": root.as_uri(), "capabilities": {}}, 1)
            if replies.get(timeout=10) != 1:
                return 3
            send(child.stdin, "initialized", {})
            send(child.stdin, "workspace/executeCommand", {"command": "slang.setBuildFile", "arguments": [str(context)]}, 2)
            if replies.get(timeout=30) != 2:
                return 4
            send(child.stdin, "textDocument/didOpen", {"textDocument": {"uri": active_uri, "languageId": "systemverilog", "version": 1, "text": input_text}})
            send(child.stdin, "textDocument/didSave", {"textDocument": {"uri": active_uri}, "text": input_text})
            observations: list[Observation] = []
            while len(observations) < 8:
                try:
                    entry = active_rows.get(timeout=3)
                except queue.Empty:
                    break
                observations.append(entry)
            print(f"active_publications={len(observations)}")
            for item in observations:
                print(json.dumps(item, separators=(",", ":")))
            return 0 if observations and observations[-1]["active_missing"] and not observations[-1]["other_unknown"] else 5
        finally:
            child.terminate()
            try:
                child.wait(timeout=3)
            except subprocess.TimeoutExpired:
                child.kill()
                child.wait(timeout=3)


raise SystemExit(main(*(Path(argument).resolve(strict=True) for argument in sys.argv[1:])))
