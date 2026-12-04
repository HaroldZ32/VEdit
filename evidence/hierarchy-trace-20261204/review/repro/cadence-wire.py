#!/usr/bin/env python3
from __future__ import annotations

import json
import os
import sys
import time
from pathlib import Path
from typing import BinaryIO, Literal, TypedDict

import wire


class CadenceEvent(TypedDict):
    ms: int
    session: int
    method: str
    expected_semicolon: bool
    active: bool
    expected_missing: bool
    unexpected_boundary_missing: bool
    syntax_error: bool
    prerequisite_error: bool


original_forward = wire.forward


def cadence_forward(
    source: BinaryIO,
    destination: BinaryIO,
    log_fd: int,
    direction: Literal["client", "server"],
) -> None:
    """Relay complete frames and retain synthetic diagnostic and rebuild markers."""
    while packet := wire.frame(source):
        header, payload = packet
        destination.write(header)
        destination.write(payload)
        destination.flush()
        message = json.loads(payload)
        method = message.get("method", "")
        params = message.get("params", {})
        if method in {"initialize", "textDocument/didChange", "textDocument/didSave"}:
            pass
        elif method == "workspace/executeCommand" and params.get("command") == "slang.setBuildFile":
            method = "slang.setBuildFile"
        elif method == "textDocument/publishDiagnostics" and params.get("uri", "").endswith(
            os.environ.get("QA_ACTIVE_SUFFIX", "/chain16.sv"),
        ):
            pass
        else:
            continue
        rows = params.get("diagnostics", [])
        messages = [row.get("message", "") for row in rows]
        semicolon = any("expected ';'" in message for message in messages)
        expected_missing = any("true_missing_active_d394" in message for message in messages)
        boundary_missing = any("unknown module" in message and "true_missing_active_d394" not in message for message in messages)
        syntax_error = semicolon or any("expected" in message for message in messages)
        prerequisite_error = any(
            row.get("severity") == 1
            and any(token in row.get("message", "") for token in ("qa_types", "qa_bus", "settings.svh"))
            for row in rows
        )
        event: CadenceEvent = {
            "ms": time.clock_gettime_ns(time.CLOCK_BOOTTIME) // 1_000_000,
            "session": os.getpid(),
            "method": method,
            "expected_semicolon": semicolon,
            "active": method == "textDocument/publishDiagnostics",
            "expected_missing": expected_missing,
            "unexpected_boundary_missing": boundary_missing,
            "syntax_error": syntax_error,
            "prerequisite_error": prerequisite_error,
        }
        os.write(log_fd, (json.dumps(event, separators=(",", ":")) + "\n").encode())


wire.forward = cadence_forward
os.environ["VEDIT_REPRO_EVENTS"] = str(Path(os.environ["QA_CADENCE_WIRE"]))
raise SystemExit(wire.tap(sys.argv[1:]))
