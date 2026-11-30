#!/usr/bin/env bash
set -euo pipefail

app=${1:?immutable app path}
revision=${2:?unique label}
qa=$(dirname "$0")
export DISPLAY=:34 QT_QPA_PLATFORM=xcb QT_OPENGL=software LIBGL_ALWAYS_SOFTWARE=1 VEDIT_XTST=/xtst.so.6
Xvfb "$DISPLAY" -screen 0 1440x1080x24 -ac -nolisten tcp > "$qa/nav-$revision-xvfb.log" 2>&1 &
display_pid=$!
trap 'kill "$display_pid" 2>/dev/null || true' EXIT
for i in {1..50}; do test ! -S /tmp/.X11-unix/X34 || break; sleep 0.1; done
test -S /tmp/.X11-unix/X34
for mode in standalone project; do
  label=integrated-nav-$mode-$revision
  bash "$qa/run-native.sh" "$app" "$qa/paired-control" "$mode" "$label" 9500 &
  app_pid=$!
  sleep 2
  "$qa/capture-x11" "$qa/$label-before.png"
  VEDIT_EDITOR_CLICK=570,165 python3 "$qa/native_keys.py" "$mode"
  sleep 2
  "$qa/capture-x11" "$qa/$label-after.png"
  python3 "$qa/native_keys.py" undo
  code=0
  wait "$app_pid" || code=$?
  printf 'interaction_case=%s exit=%s\n' "$mode" "$code"
  python3 "$qa/summarize.py" "$qa/runs/$label"/state.*/wire.jsonl
done
