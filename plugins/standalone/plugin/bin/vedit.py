"""Small, standard-library client for the VEdit plugin protocol."""

from __future__ import annotations

import json
import sys
from collections import deque
from collections.abc import Callable
from pathlib import Path
from typing import Final, NewType, TypeAlias, TypedDict

Json: TypeAlias = None | bool | int | float | str | list["Json"] | dict[str, "Json"]
Params: TypeAlias = dict[str, Json]
RequestId: TypeAlias = str | int
CallId = NewType("CallId", str)
Handler: TypeAlias = Callable[[Params], None]
FRAME_LIMIT: Final = 1_048_576


class Init(TypedDict):
    pluginId: str
    pluginRoot: Path


class RpcError(Exception):
    def __init__(self, code: int, message: str) -> None:
        super().__init__(message)
        self.code = code


class SessionEnded(Exception):
    """The host closed the connection or requested shutdown."""


def read_frame() -> Params:
    """Read one bounded UTF-8 protocol frame from the host."""
    frame = sys.stdin.buffer.readline(FRAME_LIMIT + 2)
    if not frame:
        raise SessionEnded
    if len(frame) > FRAME_LIMIT + 1 or not frame.endswith(b"\n"):
        raise RpcError(-32600, "Invalid frame length or delimiter")
    try:
        message: Json = json.loads(frame.decode("utf-8"))
    except (UnicodeError, json.JSONDecodeError) as error:
        raise RpcError(-32700, "Invalid UTF-8 JSON") from error
    if not isinstance(message, dict) or message.get("jsonrpc") != "2.0":
        raise RpcError(-32600, "Expected a JSON-RPC 2.0 object")
    return message


def send_frame(fields: Params) -> None:
    """Send one UTF-8 protocol frame and flush it immediately."""
    frame = json.dumps({"jsonrpc": "2.0", **fields}, allow_nan=False,
                       ensure_ascii=False, separators=(",", ":")).encode("utf-8")
    if len(frame) > FRAME_LIMIT:
        raise RpcError(-32005, "Outgoing frame too large")
    sys.stdout.buffer.write(frame + b"\n")
    sys.stdout.buffer.flush()


def reply(request_id: RequestId, result: Json) -> None:
    send_frame({"id": request_id, "result": result})


def reject(request_id: RequestId, code: int, message: str) -> None:
    send_frame({"id": request_id, "error": {"code": code, "message": message}})


def request_id_of(message: Params) -> RequestId:
    value = message.get("id")
    if isinstance(value, str) and value:
        return value
    if type(value) is int and 0 <= value <= 9_007_199_254_740_991:
        return value
    raise RpcError(-32600, "Invalid request ID")


class Plugin:
    """Run one plugin session and dispatch events serially between calls."""

    def __init__(self) -> None:
        self._serial = 0
        self._handlers: dict[str, Handler] = {}
        self._events: deque[Params] = deque()

    def on(self, event: str, handler: Handler) -> None:
        """Register a handler for a notification from the editor."""
        self._handlers[event] = handler

    def call(self, method: str, params: Params) -> Json:
        """Call an editor service and return its result or raise RpcError."""
        self._serial += 1
        request_id = CallId(f"call-{self._serial}")
        send_frame({"id": request_id, "method": method, "params": params})
        while True:
            message = read_frame()
            if "method" in message:
                if "id" in message:
                    self._handle_request(message)
                else:
                    self._events.append(message)
                continue
            if message.get("id") != request_id:
                raise RpcError(-32600, "Unexpected response ID")
            if "result" in message and "error" not in message:
                return message["result"]
            error = message.get("error")
            if isinstance(error, dict) and "result" not in message:
                code, text = error.get("code"), error.get("message")
                if type(code) is int and isinstance(text, str):
                    raise RpcError(code, text)
            raise RpcError(-32600, "Malformed service response")

    def run(self, initialize: Callable[[Init], None]) -> None:
        """Accept protocol v1, run initialization, then handle editor events."""
        try:
            self._initialize(read_frame(), initialize)
            while True:
                event = self._events.popleft() if self._events else read_frame()
                if "id" in event:
                    self._handle_request(event)
                    continue
                name, params = event.get("method"), event.get("params")
                if isinstance(name, str) and isinstance(params, dict) and name in self._handlers:
                    try:
                        self._handlers[name](params)
                    except RpcError as error:
                        print(f"{name} failed ({error.code}): {error}", file=sys.stderr)
        except SessionEnded:
            return

    @staticmethod
    def _initialize(message: Params, initialize: Callable[[Init], None]) -> None:
        request_id = request_id_of(message)
        params = message.get("params")
        if message.get("method") != "initialize" or not isinstance(params, dict):
            reject(request_id, -32004, "Expected initialize")
            raise SessionEnded
        version = params.get("protocolVersion")
        plugin_id, plugin_root = params.get("pluginId"), params.get("pluginRoot")
        if (type(version) is not int or version != 1
                or not isinstance(plugin_id, str) or not isinstance(plugin_root, str)):
            reject(request_id, -32602, "Expected version 1 and a plugin ID and root")
            raise SessionEnded
        try:
            initialize({"pluginId": plugin_id, "pluginRoot": Path(plugin_root)})
        except RpcError as error:
            reject(request_id, error.code, str(error))
            raise SessionEnded from error
        reply(request_id, {"protocolVersion": 1})

    @staticmethod
    def _handle_request(message: Params) -> None:
        request_id = request_id_of(message)
        if message.get("method") == "shutdown":
            reply(request_id, None)
            raise SessionEnded
        reject(request_id, -32601, "Unknown host request")
