#!/usr/bin/env bash
set -euo pipefail

ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)

# The plugin manifest versions are independent of the editor release version.
plugin_release_names() {
  python3 - "$ROOT/plugins" <<'PY'
import json
from pathlib import Path
import re
import sys

plugins = Path(sys.argv[1])
for plugin_id in ("scala", "spinalhdl", "chisel"):
    with (plugins / plugin_id / "plugin.json").open(encoding="utf-8") as handle:
        manifest = json.load(handle)
    version = manifest["version"]
    if manifest["id"] != plugin_id or not re.fullmatch(r"(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)", version):
        raise SystemExit(f"Invalid release manifest for {plugin_id}")
    print(f"vedit-{plugin_id}-{version}-linux-x86_64.vepk")
PY
}

sdk_release_names() {
  printf '%s\n' "vedit-plugin-sdk-$1-linux-x86_64.tar.gz" \
               "vedit-plugin-template-$1-linux-x86_64.tar.gz"
}

if [[ "${BASH_SOURCE[0]}" == "$0" ]]; then
  plugin_release_names
  sdk_release_names "${1:?editor release version required}"
fi
