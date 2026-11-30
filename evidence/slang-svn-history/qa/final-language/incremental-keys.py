#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
# ─── How to run ───
# Run inside Xvfb after the app has loaded the active editor.
# In the pinned offline image use `python3 native_keys.py standalone|project`.
# ──────────────────
from __future__ import annotations

import ctypes
import os
import sys
import time
from contextlib import contextmanager
from collections.abc import Iterator
from ctypes import c_char_p, c_int, c_long, c_uint, c_ulong, c_void_p


class WindowAttributes(ctypes.Structure):
    _fields_ = [
        ("x", c_int), ("y", c_int), ("width", c_int), ("height", c_int),
        ("border_width", c_int), ("depth", c_int), ("visual", c_void_p),
        ("root", c_ulong), ("klass", c_int), ("bit_gravity", c_int),
        ("win_gravity", c_int), ("backing_store", c_int),
        ("backing_planes", c_ulong), ("backing_pixel", c_ulong),
        ("save_under", c_int), ("colormap", c_ulong), ("map_installed", c_int),
        ("map_state", c_int), ("all_event_masks", c_long), ("your_event_mask", c_long),
        ("do_not_propagate_mask", c_long), ("override_redirect", c_int), ("screen", c_void_p),
    ]


@contextmanager
def display(x11: ctypes.CDLL) -> Iterator[int]:
    x11.XOpenDisplay.argtypes = [c_char_p]
    x11.XOpenDisplay.restype = c_void_p
    x11.XCloseDisplay.argtypes = [c_void_p]
    connection = x11.XOpenDisplay(None)
    if not connection:
        raise SystemExit("Could not connect to Xvfb")
    try:
        yield connection
    finally:
        x11.XCloseDisplay(connection)


def main() -> None:
    if len(sys.argv) != 2 or sys.argv[1] not in {"unsaved", "saved"}:
        raise SystemExit("usage: incremental-keys.py unsaved|saved")
    x11 = ctypes.CDLL("libX11.so.6")
    xtst = ctypes.CDLL(os.environ.get("VEDIT_XTST", "libXtst.so.6"))
    x11.XStringToKeysym.argtypes = [c_char_p]
    x11.XStringToKeysym.restype = c_ulong
    x11.XKeysymToKeycode.argtypes = [c_void_p, c_ulong]
    x11.XKeysymToKeycode.restype = c_uint
    x11.XSync.argtypes = [c_void_p, c_int]
    x11.XDefaultRootWindow.argtypes = [c_void_p]
    x11.XDefaultRootWindow.restype = c_ulong
    x11.XQueryTree.argtypes = [c_void_p, c_ulong, ctypes.POINTER(c_ulong),
                              ctypes.POINTER(c_ulong), ctypes.POINTER(ctypes.POINTER(c_ulong)),
                              ctypes.POINTER(c_uint)]
    x11.XFetchName.argtypes = [c_void_p, c_ulong, ctypes.POINTER(c_char_p)]
    x11.XGetWindowAttributes.argtypes = [c_void_p, c_ulong, ctypes.POINTER(WindowAttributes)]
    x11.XSetInputFocus.argtypes = [c_void_p, c_ulong, c_int, c_ulong]
    x11.XFree.argtypes = [c_void_p]
    xtst.XTestFakeKeyEvent.argtypes = [c_void_p, c_uint, c_int, c_ulong]
    with display(x11) as connection:
        root = x11.XDefaultRootWindow(connection)
        parent = c_ulong()
        returned_root = c_ulong()
        children = ctypes.POINTER(c_ulong)()
        count = c_uint()
        if not x11.XQueryTree(connection, root, ctypes.byref(returned_root), ctypes.byref(parent),
                             ctypes.byref(children), ctypes.byref(count)):
            raise SystemExit("Could not enumerate Xvfb windows")
        names: list[str] = []
        focused = False
        for index in reversed(range(count.value)):
            window = children[index]
            attributes = WindowAttributes()
            if not x11.XGetWindowAttributes(connection, window, ctypes.byref(attributes)):
                continue
            name = c_char_p()
            if x11.XFetchName(connection, window, ctypes.byref(name)):
                value = (name.value or b"").decode(errors="replace")
                x11.XFree(name)
            else:
                value = ""
            names.append(f"{value} ({attributes.width}x{attributes.height}, map={attributes.map_state})")
            if attributes.map_state == 2 and attributes.width > 500 and attributes.height > 300:
                x11.XSetInputFocus(connection, window, 1, 0)
                focused = True
                break
        x11.XFree(children)
        if not focused:
            raise SystemExit(f"VEdit window did not appear on Xvfb: {names!r}")
        print(f"Focused window title: {names[-1]}")

        def key(name: bytes, press: bool) -> None:
            code = x11.XKeysymToKeycode(connection, x11.XStringToKeysym(name))
            if not code or not xtst.XTestFakeKeyEvent(connection, code, int(press), 0):
                raise SystemExit(f"Could not inject key {name!r}")

        def tap(name: bytes) -> None:
            key(name, True)
            key(name, False)

        if click_position := os.environ.get("VEDIT_EDITOR_CLICK"):
            x, y = map(int, click_position.split(",", 1))
            xtst.XTestFakeMotionEvent.argtypes = [c_void_p, c_int, c_int, c_int, c_ulong]
            xtst.XTestFakeButtonEvent.argtypes = [c_void_p, c_uint, c_int, c_ulong]
            xtst.XTestFakeMotionEvent(connection, -1, x, y, 0)
            xtst.XTestFakeButtonEvent(connection, 1, 1, 0)
            xtst.XTestFakeButtonEvent(connection, 1, 0, 0)
            x11.XSync(connection, 0)
            time.sleep(0.15)

        def control(name: bytes) -> None:
            key(b"Control_L", True)
            tap(name)
            key(b"Control_L", False)

        def shift(name: bytes) -> None:
            key(b"Shift_L", True)
            tap(name)
            key(b"Shift_L", False)

        mode = sys.argv[1]
        control(b"Home")
        tap(b"Down")
        for name in (b"loosenew u" if mode == "unsaved" else b"savednew v"):
            tap(b"space" if name == ord(" ") else bytes([name]))
        shift(b"9")
        shift(b"0")
        tap(b"semicolon")
        x11.XSync(connection, 0)
        time.sleep(float(os.environ.get("VEDIT_INPUT_SETTLE_SEC", "1.2")))
        if mode == "saved":
            control(b"s")
            x11.XSync(connection, 0)
            time.sleep(0.65)
        control(b"Home")
        tap(b"Down")
        for _ in range(4):
            tap(b"Right")
        tap(b"F12")
        x11.XSync(connection, 0)
        print(f"Typed a previously unseen module reference and requested its definition ({mode})")


if __name__ == "__main__":
    main()
