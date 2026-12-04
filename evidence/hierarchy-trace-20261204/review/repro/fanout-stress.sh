#!/usr/bin/env bash
set -euo pipefail
app=$(realpath "${1:?app}")
artifact=$(realpath "${2:?scratch}")
review=/vedit-build/target/hierarchy-trace-review
input=$review/x11-input
fixture=$artifact/fixture
state=$artifact/state
export HOME=$artifact/home XDG_RUNTIME_DIR=$artifact/runtime
export XDG_CACHE_HOME=$artifact/cache XDG_CONFIG_HOME=$artifact/config XDG_DATA_HOME=$artifact/data
export VEDIT_NO_ENV_AUTOCAPTURE=1 VEDIT_NO_STARTUP_WELCOME=1 QT_QPA_PLATFORM=xcb
export QT_OPENGL=software LIBGL_ALWAYS_SOFTWARE=1 PATH=/vedit-build/target/hierarchy-trace-tools/bin:$PATH
export VEDIT_SLANG=/vedit-build/build/slang/out/slang
server=$review/release-slang-server
mkdir -m 700 "$HOME" "$XDG_RUNTIME_DIR" "$state" "$fixture"
printf '%s\n' 'module leaf; wire x; endmodule' > "$fixture/leaf.sv"
printf '%s\n' 'module top; for (genvar i=0;i<20000;i++) begin:g leaf u(); end endmodule' > "$fixture/top.sv"
printf '%s\n' 'top.sv' 'leaf.sv' > "$fixture/project.f"
printf '"tools.lsp_backend" = "slang"\n"tools.slang_server" = "%s"\n' "$server" > "$state/settings.toml"
sha256sum "$app" "$VEDIT_SLANG" "$server"
printf 'source_files=2 elaborated_leaf_instances=20000 query=Trace_Load active=leaf.sv token=x\n'
pid=
trap 'if [[ -n $pid ]]; then kill "$pid" 2>/dev/null || true; wait "$pid" 2>/dev/null || true; fi' EXIT
now() {
    local uptime rest
    read -r uptime rest < /proc/uptime
    printf '%s' "$((10 * 10#${uptime/./}))"
}
wait_for_window() {
    local title=$1 deadline=$((SECONDS + ${2:-20}))
    while ! "$input" "$title"; do
        if (( SECONDS >= deadline )); then "$input"; printf 'window_timeout=%s\n' "$title"; return 1; fi
        sleep 0.02
    done
}
stop() {
    "$input" VEdit Control_L+q
    wait "$pid"
    pid=
}
"$app" --state-dir "$state" --no-session-restore --project "$fixture" "$fixture/project.f" "$fixture/leaf.sv" > "$artifact/import.log" 2>&1 &
pid=$!
wait_for_window 'Import Filelist?'
import_at=$(now)
"$input" 'Import Filelist?' 52 150
wait_for_window 'leaf.sv'
shopt -s nullglob
deadline=$((SECONDS + 80))
caches=("$state/signal-trace/"*.v1)
while (( ${#caches[@]} == 0 && SECONDS < deadline )); do
    sleep 0.05
    caches=("$state/signal-trace/"*.v1)
done
[[ ${#caches[@]} == 1 ]]
printf 'cold_cache_ms=%s cache_bytes=%s\n' "$(($(now)-import_at))" "$(wc -c < "${caches[0]}")"
stop
"$app" --state-dir "$state" --no-session-restore --project "$fixture" "$fixture/leaf.sv" > "$artifact/reopen.log" 2>&1 &
pid=$!
wait_for_window 'leaf.sv'
sleep 1.5
for run in first second third; do
    "$input" VEdit 500 155
    "$input" VEdit Control_L+Home
    for ((column=0; column<18; column++)); do "$input" VEdit Right; done
    sleep 0.15
    "$input" VEdit screenshot "$artifact/$run-before.ppm"
    start=$(now)
    "$input" VEdit F9
    if ! wait_for_window 'Trace Load' 25; then
        "$input" VEdit screenshot "$artifact/$run-timeout.ppm"
        return_code=1
        exit "$return_code"
    fi
    printf 'run=%s query_visible_ms=%s\n' "$run" "$(($(now)-start))"
    sleep 0.18
    "$input" 'Trace Load' screenshot "$artifact/$run.ppm"
    "$input" 'Trace Load' Escape
    sleep 0.6
done
awk '/^VmHWM|^VmRSS/{print}' "/proc/$pid/status"
if [[ -r /sys/fs/cgroup/memory.peak ]]; then printf 'container_peak_bytes=%s\n' "$(cat /sys/fs/cgroup/memory.peak)"; fi
stop
