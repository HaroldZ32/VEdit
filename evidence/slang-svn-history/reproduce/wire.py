#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
# ─── How to run ───
# python3 wire.py summary METADATA.jsonl
# run-native.sh invokes the internal tap mode.
# ──────────────────
from __future__ import annotations

import hashlib
import json
import os
import subprocess
import sys
import time
from collections import defaultdict
from pathlib import Path
from threading import Thread
from typing import BinaryIO, Final, Literal, TypeAlias, TypedDict

Json: TypeAlias = str | int | float | bool | None | list["Json"] | dict[str, "Json"]
Direction = Literal["client", "server"]
REQUESTS: Final = frozenset({"initialize", "workspace/executeCommand", "textDocument/documentSymbol", "textDocument/definition", "shutdown"})
NOTIFICATIONS: Final = frozenset({"textDocument/didOpen", "textDocument/didChange", "textDocument/publishDiagnostics"})


class Event(TypedDict):
    pid: int
    ns: int
    direction: Direction
    method: str | None
    id: int | str | None
    bytes: int
    result_count: int | None
    diagnostic_count: int
    missing_symbol: bool
    isolated_root: bool
    error: bool


def frame(source: BinaryIO) -> tuple[bytes, bytes] | None:
    """Read a single stdio frame and retain the original header bytes."""
    first = source.readline()
    if not first:
        return None
    headers = [first]
    while headers[-1] not in {b"\r\n", b"\n"}:
        line = source.readline()
        if not line:
            raise EOFError("incomplete LSP header")
        headers.append(line)
    lengths = [int(line.partition(b":")[2]) for line in headers if line.lower().startswith(b"content-length:")]
    if len(lengths) != 1 or lengths[0] < 0:
        raise EOFError("invalid LSP content length")
    payload = source.read(lengths[0])
    if len(payload) != lengths[0]:
        raise EOFError("incomplete LSP body")
    return b"".join(headers), payload


def event_of(payload: bytes, direction: Direction, stamp: int) -> Event | None:
    """Project packets onto an allowlist without persisting request or reply text."""
    message: Json = json.loads(payload)
    if not isinstance(message, dict):
        return None
    method = message.get("method")
    request_id = message.get("id")
    if isinstance(method, str) and method not in REQUESTS | NOTIFICATIONS:
        return None
    if method is None and (direction != "server" or request_id is None):
        return None
    params = message.get("params")
    args = params if isinstance(params, dict) else {}
    root = args.get("rootUri")
    diagnostics = args.get("diagnostics")
    rows = diagnostics if isinstance(diagnostics, list) else []
    missing_symbol = any(
        isinstance(row, dict) and isinstance(text := row.get("message"), str)
        and "genuinely_missing" in text for row in rows
    )
    result = message.get("result")
    if isinstance(request_id, str):
        request_id = hashlib.sha256(request_id.encode()).hexdigest()
    return Event(
        pid=os.getpid(), ns=stamp, direction=direction,
        method=method if isinstance(method, str) else None,
        id=request_id if isinstance(request_id, (int, str)) else None,
        bytes=len(payload), result_count=len(result) if isinstance(result, list) else None,
        diagnostic_count=len(rows), missing_symbol=missing_symbol,
        isolated_root=isinstance(root, str) and "/vedit-slang-context-" in root,
        error="error" in message,
    )


def forward(source: BinaryIO, destination: BinaryIO, log_fd: int, direction: Direction) -> None:
    while packet := frame(source):
        stamp = time.monotonic_ns()
        headers, payload = packet
        destination.write(headers)
        destination.write(payload)
        destination.flush()
        event = event_of(payload, direction, stamp)
        if event is not None:
            os.write(log_fd, (json.dumps(event, separators=(",", ":")) + "\n").encode())


def upload(pipe: BinaryIO, log_fd: int) -> None:
    with pipe:
        try:
            forward(sys.stdin.buffer, pipe, log_fd, "client")
        except BrokenPipeError:
            pass


def tap(arguments: list[str]) -> int:
    server = os.environ["VEDIT_REPRO_REAL_SERVER"]
    command = [server, *arguments]
    if "--version" in arguments or "--help" in arguments:
        os.execv(server, command)
    with Path(os.environ["VEDIT_REPRO_EVENTS"]).open("ab", buffering=0) as log:
        with subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE) as child:
            if child.stdin is None or child.stdout is None:
                raise RuntimeError("missing language-server pipe")
            thread = Thread(target=upload, args=(child.stdin, log.fileno()), daemon=True)
            thread.start()
            try:
                forward(child.stdout, sys.stdout.buffer, log.fileno(), "server")
            except BrokenPipeError:
                child.terminate()
            return child.wait()


def report(events: list[Event]) -> None:
    ordered = sorted(events, key=lambda event: event["ns"])
    replies = {event["id"]: event for event in ordered if event["direction"] == "server" and event["method"] is None}
    opens = open_bytes = changes = 0
    for event in ordered:
        if event["direction"] != "client":
            continue
        method = event["method"]
        if method == "textDocument/didOpen":
            opens += 1
            open_bytes += event["bytes"]
        if method == "textDocument/didChange":
            changes += 1
        if method not in REQUESTS:
            continue
        reply = replies.get(event["id"])
        latency = "no-reply" if reply is None else f"{(reply['ns'] - event['ns']) / 1e6:.2f}ms"
        details = f" root={'isolated' if event['isolated_root'] else 'workspace'}" if method == "initialize" else ""
        outcome = "unavailable" if reply is None else f"{reply['result_count']} error={reply['error']}"
        print(f"  {method}{details} didOpen_before={opens} didOpen_bytes={open_bytes} latency={latency} result_count={outcome}")
    diagnostics = [event for event in ordered if event["method"] == "textDocument/publishDiagnostics"]
    print(f"  didOpen_total={opens} didChange={changes} diagnostic_messages={len(diagnostics)} "
          f"diagnostic_rows={sum(event['diagnostic_count'] for event in diagnostics)} "
          f"missing_module={any(event['missing_symbol'] for event in diagnostics)}")


def summarize(path: Path) -> int:
    sessions: defaultdict[int, list[Event]] = defaultdict(list)
    if path.is_file():
        with path.open(encoding="utf-8") as log:
            for line in log:
                event: Event = json.loads(line)
                sessions[event["pid"]].append(event)
    print(f"sessions={len(sessions)}")
    for index, events in enumerate(sessions.values(), start=1):
        print(f" session={index}")
        report(events)
    return 0 if sessions else 2


def main() -> int:
    if sys.argv[1:2] == ["tap"]:
        return tap(sys.argv[2:])
    if len(sys.argv) == 3 and sys.argv[1] == "summary":
        return summarize(Path(sys.argv[2]))
    raise SystemExit("usage: wire.py summary METADATA.jsonl")


if __name__ == "__main__":
    raise SystemExit(main())
