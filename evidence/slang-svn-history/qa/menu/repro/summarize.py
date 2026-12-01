#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
# ─── How to run ───
# Use `uv run --script summarize.py <wire.jsonl> [...]` or offline `python3`.
# ──────────────────
from __future__ import annotations

import json
import sys
from collections import defaultdict
from pathlib import Path
from typing import TypedDict


class Event(TypedDict):
    pid: int
    ns: int
    direction: str
    method: str | None
    id: int | str | None
    file: str
    root: str
    bytes: int
    result_count: int | None
    diagnostic_count: int
    missing_symbol: bool
    error: bool


def latency(start: Event, response: Event | None) -> str:
    if response is None:
        return "no-reply"
    elapsed = (response["ns"] - start["ns"]) / 1e6
    return f"{elapsed:.2f}ms" + (" error" if response["error"] else "")


def received(events: list[Event], request: Event) -> Event | None:
    return next((ev for ev in events if ev["direction"] == "server"
                 and ev["method"] is None and ev["id"] == request["id"]
                 and ev["ns"] >= request["ns"]), None)


def report(events: list[Event]) -> None:
    client = [event for event in events if event["direction"] == "client"]
    for request in client:
        method = request["method"]
        if method == "initialize":
            reply = received(events, request)
            root = "isolated-context" if "vedit-slang-context-" in request["root"] else "project-root"
            print(f"  initialize root={root} latency={latency(request, reply)}")
        elif method in {"workspace/executeCommand", "textDocument/documentSymbol", "textDocument/definition"}:
            reply = received(events, request)
            before = [ev for ev in client if ev["method"] == "textDocument/didOpen" and ev["ns"] < request["ns"]]
            elapsed = latency(request, reply)
            if reply is None:
                elapsed += f" observed_for={(events[-1]['ns'] - request['ns']) / 1e6:.2f}ms"
            print(f"  {method} file={request['file']} didOpen_before={len(before)} "
                  f"didOpen_bytes={sum(ev['bytes'] for ev in before)} latency={elapsed} "
                  f"result_count={reply['result_count'] if reply else 'unavailable'}")
    opens = [ev for ev in client if ev["method"] == "textDocument/didOpen"]
    diagnostics = [ev for ev in events if ev["method"] == "textDocument/publishDiagnostics"]
    print(f"  didOpen_total={len(opens)} first_files={','.join(ev['file'] for ev in opens[:4])} "
          f"didChange={sum(ev['method'] == 'textDocument/didChange' for ev in client)} "
          f"diagnostic_messages={len(diagnostics)} target_negative={any(ev['missing_symbol'] for ev in diagnostics)}")


def main() -> None:
    if len(sys.argv) < 2:
        raise SystemExit("usage: summarize.py WIRE_JSONL [WIRE_JSONL ...]")
    for name in sys.argv[1:]:
        path = Path(name)
        sessions: defaultdict[int, list[Event]] = defaultdict(list)
        with path.open(encoding="utf-8") as raw:
            for line in raw:
                event: Event = json.loads(line)
                sessions[event["pid"]].append(event)
        name = path.parent.parent.name if path.name == "wire.jsonl" else path.stem
        print(f"case={name} sessions={len(sessions)}")
        for index, events in enumerate(sessions.values(), start=1):
            print(f" session={index}")
            report(events)


if __name__ == "__main__":
    main()
