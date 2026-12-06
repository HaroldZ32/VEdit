#!/usr/bin/env python3
"""Check relative links and fragment anchors in the release-facing docs.

Read-only. External http(s) links are not fetched; the v0.7.0 GitHub URLs are
pre-publication targets and are checked by the release process after tagging.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FILES = [
    "README.md",
    "docs/USER_GUIDE.md",
    "docs/BUILD.md",
    "docs/RELEASING.md",
    "docs/PLUGIN_DEVELOPMENT.md",
    "docs/PLUGIN_PACKAGE.md",
    "docs/PLUGIN_PROTOCOL.md",
    "docs/releases/0.7.0.md",
]


def slug(heading):
    heading = heading.strip().lower()
    heading = re.sub(r"[^\w\u4e00-\u9fff -]", "", heading)
    return heading.replace(" ", "-")


def anchors(path):
    found = set()
    with open(os.path.join(ROOT, path), encoding="utf-8") as handle:
        for line in handle:
            match = re.match(r"^(#{1,6})\s+(.*)$", line)
            if match:
                found.add(slug(match.group(2)))
    return found


def main():
    broken = []
    for rel in FILES:
        base = os.path.dirname(rel)
        with open(os.path.join(ROOT, rel), encoding="utf-8") as handle:
            for line_no, line in enumerate(handle, 1):
                for match in re.finditer(r"\[[^\]]*\]\(([^)]+)\)", line):
                    target = match.group(1)
                    if target.startswith(("http", "mailto:")):
                        continue
                    path, _, fragment = target.partition("#")
                    resolved = path or rel
                    if not os.path.exists(os.path.join(ROOT, resolved)):
                        resolved = os.path.normpath(os.path.join(base, path))
                    if not os.path.exists(os.path.join(ROOT, resolved)):
                        broken.append((rel, line_no, target, "missing file"))
                        continue
                    if fragment and fragment not in anchors(resolved):
                        broken.append((rel, line_no, target, "missing anchor"))
    for item in broken:
        print("BROKEN %s:%d %s (%s)" % item)
    print(f"checked {len(FILES)} files; broken relative links/anchors: {len(broken)}")
    return 1 if broken else 0


if __name__ == "__main__":
    sys.exit(main())
