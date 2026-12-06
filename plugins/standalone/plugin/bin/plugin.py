from vedit import Init, Json, Params, Plugin

vedit = Plugin()


def controls(status: str) -> list[Json]:
    return [
        {"id": "status", "type": "label", "text": status},
        {"id": "ping", "type": "button", "text": "Say Hello"},
        {"id": "input", "type": "input", "text": ""},
    ]


def initialize(_context: Init) -> None:
    vedit.call("command.register", {"id": "show", "title": "Show Hello Panel"})
    vedit.call("dock.create", {"id": "hello", "title": "Hello Panel", "controls": controls("Ready")})


def show_command(event: Params) -> None:
    if event["id"] == "show":
        vedit.call("dock.update", {"id": "hello", "controls": controls("Panel opened")})
        vedit.call("dock.show", {"id": "hello"})


def activate_control(event: Params) -> None:
    if event["dockId"] != "hello":
        return
    control, value = event["controlId"], event["value"]
    if control == "ping":
        vedit.call("dock.update", {"id": "hello", "controls": controls("Hello from VEdit")})
    if control == "input" and isinstance(value, str):
        vedit.call("dock.update", {"id": "hello", "controls": controls(f"Hello, {value}")})


vedit.on("command.invoked", show_command)
vedit.on("dock.activated", activate_control)
vedit.run(initialize)
