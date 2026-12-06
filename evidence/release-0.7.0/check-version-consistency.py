#!/usr/bin/env python3
"""Check that the live VEdit version references all say 0.7.0.

Read-only. Historical release notes, third-party dependency versions and
historical evidence logs keep their original values and are exempted below.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
VERSION = "0.7.0"
failures = []


def expect(label, actual, expected=VERSION):
    ok = actual == expected
    print(f"[{'PASS' if ok else 'FAIL'}] {label}: {actual!r}")
    if not ok:
        failures.append(label)


def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


def match1(path, pattern, label):
    found = re.search(pattern, read(path))
    expect(label, found.group(1) if found else "<missing>")


match1("Cargo.toml", r'(?m)^version = "([^"]+)"', "Cargo.toml workspace.package.version")
match1("CMakeLists.txt", r"project\(VEdit VERSION ([^ ]+)", "CMakeLists project VERSION")
match1(
    "src/terminal/CMakeLists.txt",
    r"project\(VEditTerminal VERSION ([^ ]+)",
    "src/terminal project VERSION",
)
match1(
    "src/app/main.cpp",
    r'setApplicationVersion\(QStringLiteral\("([^"]+)"\)\)',
    "src/app/main.cpp application version",
)

lock = read("Cargo.lock")
workspace = [
    "vd-app", "vd-config", "vd-deeplint", "vd-editor", "vd-ffi", "vd-fim",
    "vd-lsp", "vd-search", "vd-settings", "vd-syntax", "vd-vcs",
]
for name in workspace:
    m = re.search(
        r'\[\[package\]\]\nname = "' + re.escape(name) + r'"\nversion = "([^"]+)"',
        lock,
    )
    expect(f"Cargo.lock {name}", m.group(1) if m else "<missing>")

match1(
    "docs/BUILD.md", r"\*\*版本号\*\*为 \*\*([^*]+)\*\*", "docs/BUILD.md version statement"
)

product_files = [
    ("README.md", r"releases/tag/v([0-9.]+)", "README.md release tag"),
    ("README.md", r"VEdit-([0-9.]+)-x86_64\.AppImage", "README.md AppImage name"),
    ("README.md", r"docs/releases/([0-9.]+)\.md", "README.md release-notes link"),
    ("docs/USER_GUIDE.md", r"releases/tag/v([0-9.]+)", "USER_GUIDE release tag"),
    ("docs/USER_GUIDE.md", r"VEdit-([0-9.]+)-x86_64\.AppImage", "USER_GUIDE AppImage name"),
    ("packaging/runtime/verify/STEPS.md", r"vedit-app ([0-9.]+)", "STEPS --version text"),
    ("docs/releases/0.7.0.md", r"vedit-([0-9.]+)-linux-x86_64\.tar\.gz", "0.7.0 notes tar.gz name"),
    ("docs/releases/0.7.0.md", r"vedit-plugin-sdk-([0-9.]+)-linux", "0.7.0 notes SDK name"),
    ("docs/rust-crates.txt", r"vd-app\t([0-9.]+)", "rust-crates vd-app version"),
]
for path, pattern, label in product_files:
    match1(path, pattern, label)

# Every remaining 0.6.3 reference must be historical or third-party.
allowed = [
    "docs/releases/0.6.3.md",
    "build/gui-spike/app/Cargo.lock",
    "scripts/docker/rpm-baseline.txt",
    "docs/rust-crates.txt",
    "Cargo.lock",
]
stale = []
for path in ROOT.rglob("*"):
    if not path.is_file():
        continue
    rel = path.relative_to(ROOT).as_posix()
    if rel.startswith((".git/", "target/", "evidence/")) or "/evidence/" in rel:
        continue
    if rel in allowed:
        continue
    try:
        text = path.read_text(encoding="utf-8")
    except (UnicodeDecodeError, OSError):
        continue
    if "0.6.3" in text:
        stale.append(rel)
expect("no unexpected live 0.6.3 references", str(stale), "[]")

if failures:
    print(f"FAILED: {len(failures)} check(s): {failures}")
    sys.exit(1)
print(f"PASS: all live version references are {VERSION}")
