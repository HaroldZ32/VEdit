#!/usr/bin/env bash
set -euo pipefail

if (( $# < 3 || $# > 5 )) || [[ $# == 5 && $4 != --reuse-archives ]]; then
  echo "Usage: $0 APPDIR EMPTY_OUTPUT_DIR EDITOR_VERSION [STAGED_PLUGIN_ROOTS | --reuse-archives PREVIOUS_PLUGIN_RELEASE]" >&2
  exit 2
fi

HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
source "$HERE/release-assets.sh"
appdir=$(realpath -e -- "$1")
out=$(realpath -e -- "$2")
version=$3
if [[ ! "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+(-[0-9A-Za-z]+([.-][0-9A-Za-z]+)*)?$ ]]; then
  echo "Invalid editor release version: $version" >&2
  exit 2
fi
if [[ ! -x "$appdir/AppRun" || -n "$(find "$out" -mindepth 1 -maxdepth 1 -print -quit)" ]]; then
  echo "Expected a packaged AppDir and an empty output directory" >&2
  exit 2
fi

work=$(mktemp -d "${TMPDIR:-/tmp}/vedit-plugin-build.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
staged="$work/plugins"
plugin_names=$(plugin_release_names)
mapfile -t archives <<< "$plugin_names"
mapfile -t sdk_archives < <(sdk_release_names "$version")

case $# in
  3)
    mkdir -p "$staged"
    bash "$ROOT/plugins/scala/build.sh" --out "$staged"
    for id in spinalhdl chisel; do
      bash "$ROOT/plugins/$id/build.sh" --scala "$staged/scala" --out "$staged"
    done
    ;;
  4) staged=$(realpath -e -- "$4") ;;
  5)
    mkdir -p "$staged"
    bash "$HERE/stage-reused.sh" "$5" "$staged"
    ;;
esac
bash "$ROOT/scripts/package-plugin-sdk.sh" "$version" "$out"

for archive in "${archives[@]}"; do
  id=${archive#vedit-}
  id=${id%%-*}
  time "$appdir/AppRun" --vepk pack "$staged/$id" "$out/$archive"
  "$appdir/AppRun" --vepk validate "$out/$archive"
  "$appdir/AppRun" --vepk inspect "$out/$archive" > "$work/$id.json"
  python3 - "$ROOT/plugins/$id/plugin.json" "$work/$id.json" <<'PY'
import json
import sys

with open(sys.argv[1], encoding="utf-8") as source, open(sys.argv[2], encoding="utf-8") as archive:
    if json.load(source) != json.load(archive):
        raise SystemExit(f"Packaged manifest differs from source: {sys.argv[1]}")
PY
  du -sb -- "$staged/$id"
  stat -c 'PACKAGE %n %s bytes' "$out/$archive"
done

(
  cd "$out"
  sha256sum -- "${archives[@]}" "${sdk_archives[@]}" > SHA256SUMS.plugins
  sha256sum --check --strict SHA256SUMS.plugins
)
