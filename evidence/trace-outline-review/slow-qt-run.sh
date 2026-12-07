#!/usr/bin/env bash
set -euo pipefail
probe_dir=/vedit-build/target/trace-outline-slow-qt
build_dir=/vedit-build/target/trace-outline-review-qt
image_note='Qt 6.10.2 / KF6 6.24.0 in sha256:eef5d09cf639998ef7d3834fc8f9d41e71f1f947be1afa2f673e14b07fca1050'
slang=/vedit-build/target/outline-debug/bin/slang
export VEDIT_TRACE_PROBE_SLANG="$slang"
probe_runtime=$(mktemp -d /tmp/trace-outline-slow-qt.XXXXXX)
export VEDIT_TRACE_PROBE_MARKERS="$probe_runtime/markers"
cat > "$probe_runtime/slang-wrapper" <<'WRAPPER'
#!/usr/bin/env bash
set -euo pipefail
for arg in "$@"; do
  if [[ "$arg" == --Mall ]]; then
    printf '%s\n' 'Saved trace Slang --Mall delay-start' >> "$VEDIT_TRACE_PROBE_MARKERS"
    sleep 31
    printf '%s\n' 'Saved trace Slang --Mall delay-ended; invoking pinned compiler' >> "$VEDIT_TRACE_PROBE_MARKERS"
    break
  fi
done
exec "$VEDIT_TRACE_PROBE_SLANG" "$@"
WRAPPER
chmod +x "$probe_runtime/slang-wrapper"
printf '%s\n' "$image_note" 'Compile the separate probe with the prebuilt isolated Qt trace target flags and libraries.'
sha256sum "$probe_dir/probe.cpp" "$probe_dir/run.sh" "$build_dir/src/app/vedit-signal-trace-selftest" "$slang"
"$slang" --version
cd "$build_dir"
original_object='src/app/CMakeFiles/vedit-signal-trace-selftest.dir/signal_trace_selftest.cpp.o'
original_cpp='/vedit-build/src/app/signal_trace_selftest.cpp'
compile=$(ninja -t commands vedit-signal-trace-selftest | awk '/ -c \/vedit-build\/src\/app\/signal_trace_selftest[.]cpp$/')
link=$(ninja -t commands vedit-signal-trace-selftest | awk '/ -o src\/app\/vedit-signal-trace-selftest /')
test -n "$compile" && test -n "$link"
compile=${compile//"$original_object"/"$probe_dir/probe.o"}
compile=${compile//"$original_cpp"/"$probe_dir/probe.cpp"}
link=${link//"$original_object"/"$probe_dir/probe.o"}
link=${link//"-o src/app/vedit-signal-trace-selftest "/"-o $probe_dir/slow-qt-probe "}
link=${link//"src/app/CMakeFiles/vedit-signal-trace-selftest.dir/link.d"/"$probe_dir/probe-link.d"}
[[ "$compile" == *" -c $probe_dir/probe.cpp" && "$link" == *"-o $probe_dir/slow-qt-probe "* ]]
bash -ec "$compile"
bash -ec "$link"
sha256sum "$probe_dir/slow-qt-probe" "$build_dir/src/app/vedit-signal-trace-selftest"
Xvfb -displayfd 1 -screen 0 1280x900x24 -nolisten tcp > "$probe_runtime/display" 2> "$probe_runtime/xvfb.err" &
xvfb_id=$!
trap 'kill "$xvfb_id" 2>/dev/null || true' EXIT
for attempt in $(seq 1 100); do
  test ! -s "$probe_runtime/display" || break
  kill -0 "$xvfb_id"
  sleep 0.1
done
if ! read -r display < "$probe_runtime/display"; then
  awk '{print}' "$probe_runtime/xvfb.err" >&2
  exit 99
fi
printf 'Qt platform=xcb DISPLAY=:%s; delay is 31 seconds on the saved trace --Mall call only\n' "$display"
status=0
env DISPLAY=":$display" QT_QPA_PLATFORM=xcb VEDIT_NO_ENV_AUTOCAPTURE=1 LC_ALL=C.UTF-8 \
  VEDIT_SLANG_SERVER=/vedit-build/target/outline-debug/bin/slang-server \
  VEDIT_VERIBLE_LS=/vedit-build/target/outline-debug/bin/verible-verilog-ls \
  timeout 75s "$probe_dir/slow-qt-probe" /vedit-build/tests/fixtures/signal_trace "$probe_runtime/slang-wrapper" || status=$?
if test -f "$VEDIT_TRACE_PROBE_MARKERS"; then
  awk '{print}' "$VEDIT_TRACE_PROBE_MARKERS"
else
  printf '%s\n' 'FAIL missing evidence of the saved trace delay'
  exit 2
fi
if ! grep -Fxq 'Saved trace Slang --Mall delay-ended; invoking pinned compiler' "$VEDIT_TRACE_PROBE_MARKERS"; then
  printf '%s\n' 'FAIL the saved trace delay did not finish'
  exit 3
fi
exit "$status"
