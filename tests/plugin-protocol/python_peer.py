#!/usr/bin/env python3
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
# Run with the fixture checker or install the staged executable in VEdit.

from __future__ import annotations

import json
import os
import sys
from pathlib import Path
from typing import Final, TypeAlias

Json: TypeAlias = "None | bool | int | float | str | list[Json] | dict[str, Json]"
Message: TypeAlias = dict[str, Json]
TITLE: Final = "Protocol Python"
MAX_FRAME: Final = 1_048_576
EMOJI: Final[Message] = {"start": {"line": 0, "column": 1}, "end": {"line": 0, "column": 3}}


def send(message: Message) -> None:
    print(json.dumps({"jsonrpc": "2.0", **message}, ensure_ascii=False), flush=True)


def trace(kind: str, **fields: Json) -> None:
    destination = os.environ.get("VEDIT_PROTOCOL_TEST_TRACE")
    if destination:
        with Path(destination).open("a", encoding="utf-8") as stream:
            stream.write(json.dumps({"kind": kind, **fields}, ensure_ascii=False) + "\n")


def mapping(value: Json) -> Message:
    match value:
        case dict():
            return value
        case _:
            return {}


class Peer:
    """Single-threaded stdio fixture with continuations keyed by response ID."""

    def __init__(self) -> None:
        self.controls: list[Message] = json.loads(Path(__file__).with_name("controls.json").read_bytes())
        self.pending: dict[int, str] = {}
        self.next_id = 1
        self.startup_id: Json = None
        self.registrations = 0
        self.active_path: Json = None
        self.tool_id: Json = None

    def call(self, method: str, params: Message, then: str = "") -> None:
        identifier = self.next_id
        self.next_id += 1
        self.pending[identifier] = then
        send({"method": method, "params": params, "id": identifier})

    def set_status(self, status: str, then: str = "") -> None:
        controls: list[Json] = [{**self.controls[0], "text": status}, *self.controls[1:]]
        self.call("dock.update", {"id": "hello", "controls": controls}, then)

    def event(self, method: str, params: Message) -> None:
        match method:
            case "command.invoked" if params.get("id") == "show":
                trace("command", id="show")
                self.set_status("Opened", "show")
            case "dock.activated" if params.get("dockId") == "hello":
                control = params.get("controlId")
                trace("control", id=control, value=params.get("value"))
                match control:
                    case "ping":
                        self.set_status("Ping")
                        self.call("output.append", {"text": f"{TITLE}: Ping\n"})
                    case "run" | "run-long":
                        script = ("printf 'peer stdout\\n'; printf 'peer stderr\\n' >&2"
                                  if control == "run" else "printf 'peer waiting\\n'; sleep 30")
                        self.call("tool.run", {"program": "/bin/sh", "args": ["-c", script]}, "tool")
                    case "stop" if self.tool_id is not None:
                        self.call("tool.stop", {"id": self.tool_id}, "stop")
                    case "edit":
                        self.call("editor.context", {}, "context")
            case "editor.activeChanged" | "editor.saved" | "editor.projectChanged":
                trace(method, **params)
            case "tool.output":
                trace(method, **params)
            case "tool.exited":
                self.tool_id = None
                trace(method, **params)

    def response(self, message: Message) -> None:
        match message.get("id"):
            case int() as identifier if type(identifier) is int:
                continuation = self.pending.pop(identifier, "")
            case _:
                return
        if "error" in message:
            code = mapping(message["error"]).get("code")
            if continuation == "stale" and code == -32002:
                trace("editor.replaceText.conflict", code=code)
                self.call("editor.replaceText", {"path": self.active_path, "range": EMOJI,
                                                 "expectedText": "😀", "text": "Ω"}, "edit-done")
                return
            trace("error", continuation=continuation, error=message["error"])
            if self.startup_id is not None:
                send({"id": self.startup_id, "error": message["error"]})
                self.startup_id = None
            return
        payload = mapping(message.get("result"))
        match continuation:
            case "registration":
                self.registrations += 1
                if self.registrations == 2 and self.startup_id is not None:
                    send({"id": self.startup_id, "result": {"protocolVersion": 1}})
                    self.startup_id = None
            case "show":
                self.call("dock.show", {"id": "hello"})
            case "tool":
                self.tool_id = payload.get("id")
                trace("tool.started", id=self.tool_id)
            case "stop":
                trace("tool.stop.accepted")
            case "context":
                self.active_path = payload.get("activePath")
                trace("editor.context", **payload)
                if self.active_path is not None:
                    self.call("editor.getSelection", {"path": self.active_path}, "selection")
            case "selection":
                trace("editor.getSelection", **payload)
                if payload.get("range") is not None and payload.get("text") == "A":
                    self.call("editor.replaceSelection", {"path": self.active_path, "expectedRange": payload["range"],
                                                          "expectedText": "A", "text": "Z"}, "replace-selection")
                else:
                    self.read_emoji()
            case "replace-selection":
                trace("editor.replaceSelection")
                self.read_emoji()
            case "emoji":
                trace("editor.getText", **payload)
                if payload.get("text") == "😀":
                    self.call("editor.replaceText", {"path": self.active_path, "range": EMOJI,
                                                     "expectedText": "stale", "text": "Ω"}, "stale")
            case "stale":
                trace("error", continuation="stale", error="the host accepted stale text")
            case "edit-done":
                trace("editor.replaceText")
                self.call("editor.open", {"path": self.active_path, "position": {"line": 0, "column": 0}}, "navigate")
            case "navigate":
                trace("editor.open")
                self.set_status("Edited")

    def read_emoji(self) -> None:
        self.call("editor.getText", {"path": self.active_path, "range": EMOJI}, "emoji")

    def accept(self, message: Message) -> bool:
        identifier = message.get("id")
        params = mapping(message.get("params"))
        match message.get("method"):
            case "initialize" if params.get("protocolVersion") == 1:
                self.startup_id = identifier
                self.call("command.register", {"id": "show", "title": f"Show {TITLE}"}, "registration")
                self.set_up_dock()
            case "initialize":
                send({"id": identifier, "error": {"code": -32602, "message": "unsupported protocol version"}})
                return False
            case "shutdown":
                send({"id": identifier, "result": None})
                return False
            case str() as method:
                self.event(method, params)
            case _:
                self.response(message)
        return True

    def set_up_dock(self) -> None:
        self.call("dock.create", {"id": "hello", "title": TITLE, "controls": list(self.controls)}, "registration")


def main() -> None:
    peer = Peer()
    for frame in iter(lambda: sys.stdin.buffer.readline(MAX_FRAME + 2), b""):
        if not frame.endswith(b"\n") or len(frame) > MAX_FRAME + 1:
            raise SystemExit("oversized or truncated input frame")
        message: Json = json.loads(frame)
        if not peer.accept(mapping(message)):
            break


if __name__ == "__main__":
    main()
