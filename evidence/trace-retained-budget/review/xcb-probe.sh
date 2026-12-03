#!/usr/bin/env bash
set -euo pipefail

# Run from the tested checkout with a prebuilt Qt6 application.
scenario=${1:?scenario (baseline-large, baseline-small, same-file-large, same-module-large or same-module-wires)}
label=${2:?unique evidence log label}
logs=$PWD/target/trace-review-build-logs
case "$scenario" in
  baseline-large|baseline-small|same-file-large|same-module-large|same-module-wires) ;;
  *) printf 'unknown fixture %s\n' "$scenario" >&2; exit 2 ;;
esac
case "$label" in
  *[!A-Za-z0-9_-]*|'') printf 'invalid log label\n' >&2; exit 2 ;;
esac
run_logs=$logs/$label
mkdir "$run_logs"
Xvfb -displayfd 3 -screen 0 1440x960x24 -nolisten tcp -ac 3>"$run_logs/display" \
  >"$run_logs/xvfb.log" 2>&1 &
xvfb_pid=$!
app_pid=
cleanup() {
  if test -n "$app_pid"; then
    kill "$app_pid" 2>/dev/null || true
    wait "$app_pid" 2>/dev/null || true
  fi
  kill "$xvfb_pid" 2>/dev/null || true
  wait "$xvfb_pid" 2>/dev/null || true
}
trap cleanup EXIT
for ((attempt = 0; attempt < 50; attempt++)); do
  test ! -s "$run_logs/display" || break
  sleep .1
done
IFS= read -r display_number < "$run_logs/display"
export DISPLAY=:$display_number
fixture=$PWD/target/trace-review-fixtures/$scenario
install -d -m 0700 "$run_logs/xdg-runtime"
LANG=C.UTF-8 LC_ALL=C.UTF-8 LANGUAGE=en QT_QPA_PLATFORM=xcb \
  QT_OPENGL=software LIBGL_ALWAYS_SOFTWARE=1 \
  VEDIT_NO_ENV_AUTOCAPTURE=1 VEDIT_SLANG="$PWD/build/slang/out/slang" \
  LD_LIBRARY_PATH="$logs/pinned-runtime" XDG_RUNTIME_DIR="$run_logs/xdg-runtime" \
  XDG_CONFIG_HOME="$run_logs/config" XDG_CACHE_HOME="$run_logs/cache" \
  XDG_DATA_HOME="$run_logs/data" XDG_STATE_HOME="$run_logs/state" \
  target/qt6-build/src/app/vedit-app --no-session-restore \
  --state-dir "$run_logs/state" --project "$fixture" "$fixture/design.sv" \
  > "$run_logs/product.log" 2>&1 &
app_pid=$!

window_id=
for ((attempt = 0; attempt < 100; attempt++)); do
  kill -0 "$app_pid" 2>/dev/null || break
  xwininfo -root -tree > "$run_logs/window-tree.log"
  window_id=$(awk '/"[^"[:cntrl:]]*design\.sv[^"[:cntrl:]]*"/ {print $1; exit}' "$run_logs/window-tree.log")
  test -z "$window_id" || break
  sleep .2
done
test -n "$window_id"

xkeys() {
  python3 - "$window_id" "${focus_window:-$window_id}" "$@" <<'PY'
from ctypes import CDLL, c_char_p, c_int, c_uint, c_ulong, c_void_p
import sys
import time

x11 = CDLL('libX11.so.6')
xtest = CDLL('libXtst.so.6')
x11.XOpenDisplay.argtypes = [c_char_p]
x11.XOpenDisplay.restype = c_void_p
x11.XMoveResizeWindow.argtypes = [c_void_p, c_ulong, c_int, c_int, c_uint, c_uint]
x11.XSetInputFocus.argtypes = [c_void_p, c_ulong, c_int, c_ulong]
x11.XStringToKeysym.argtypes = [c_char_p]
x11.XStringToKeysym.restype = c_ulong
x11.XKeysymToKeycode.argtypes = [c_void_p, c_ulong]
x11.XKeysymToKeycode.restype = c_uint
x11.XFlush.argtypes = [c_void_p]
x11.XCloseDisplay.argtypes = [c_void_p]
xtest.XTestFakeKeyEvent.argtypes = [c_void_p, c_uint, c_int, c_ulong]
xtest.XTestFakeMotionEvent.argtypes = [c_void_p, c_int, c_int, c_int, c_ulong]
xtest.XTestFakeButtonEvent.argtypes = [c_void_p, c_uint, c_int, c_ulong]

display = x11.XOpenDisplay(None)
if not display:
    raise SystemExit('XOpenDisplay failed')
main_window = int(sys.argv[1], 16)
focus_window = int(sys.argv[2], 16)
try:
    if main_window == focus_window:
        x11.XMoveResizeWindow(display, main_window, 0, 0, 1440, 960)
    x11.XSetInputFocus(display, focus_window, 1, 0)
    x11.XFlush(display)
    for chord in sys.argv[3:]:
        if chord.startswith('click:'):
            _, x, y = chord.split(':')
            xtest.XTestFakeMotionEvent(display, -1, int(x), int(y), 0)
            xtest.XTestFakeButtonEvent(display, 1, 1, 0)
            xtest.XTestFakeButtonEvent(display, 1, 0, 0)
            x11.XFlush(display)
            time.sleep(.1)
            continue
        keys = [x11.XKeysymToKeycode(display, x11.XStringToKeysym(key.encode())) for key in chord.split('+')]
        if not all(keys):
            raise SystemExit(f'unmapped X11 key in {chord}')
        for pressed, sequence in ((1, keys), (0, reversed(keys))):
            for key in sequence:
                if not xtest.XTestFakeKeyEvent(display, key, pressed, 0):
                    raise SystemExit(f'XTest failed for {chord}')
        x11.XFlush(display)
        time.sleep(.05)
finally:
    x11.XCloseDisplay(display)
PY
}

capture() {
  local name=$1
  ffmpeg -nostdin -hide_banner -loglevel error -f x11grab -video_size 1440x960 \
    -i "$DISPLAY" -frames:v 1 -threads 1 "$run_logs/$name.png"
  tesseract "$run_logs/$name.png" stdout --psm 11 > "$run_logs/$name.txt" 2> "$run_logs/$name-ocr.log"
  if test -r "/proc/$app_pid/status"; then
    awk '/^VmHWM:|^VmRSS:/ { print }' "/proc/$app_pid/status" > "$run_logs/$name-rss.txt"
  fi
  printf 'Captured %s\n' "$run_logs/$name.png"
}

origin=(Control_L+Home Down Right Right Right Right Right Right Right)
xkeys
sleep 2
xkeys click:163:120
sleep 1
xwininfo -root -tree > "$run_logs/dialog-tree.log"
dialog_id=$(awk '/"[^"]*(Import Filelist|Import File List)[^"]*"/ {print $1; exit}' "$run_logs/dialog-tree.log")
capture import-dialog
test -n "$dialog_id"
focus_window=$dialog_id xkeys Control_L+a s o u r c e s period f Return
sleep "${TRACE_CATALOG_WAIT_SECONDS:-12}"
xkeys click:425:112 "${origin[@]}"
capture origin
xkeys F7
sleep 1
capture driver-pending
sleep "${TRACE_MIDDLE_WAIT_SECONDS:-4}"
capture driver
sleep "${TRACE_TAIL_WAIT_SECONDS:-3}"
capture driver-settled
xkeys "${origin[@]}" F9
sleep 1
capture load-pending
sleep "${TRACE_MIDDLE_WAIT_SECONDS:-4}"
capture load
sleep "${TRACE_TAIL_WAIT_SECONDS:-3}"
capture load-settled

if test "${TRACE_EXPECT_JUMPS:-0}" -eq 1; then
  awk '
    /^search: jump opened .*design[.]sv.*\(cursor=3:10\)$/ { driver++; driver_line=NR }
    /^search: jump opened .*design[.]sv.*\(cursor=4:14\)$/ { load++; load_line=NR }
    END {
      printf "expected_jumps driver=%d load=%d\n", driver, load
      exit (driver != 1 || load != 1 || driver_line >= load_line)
    }
  ' "$run_logs/product.log"
fi
