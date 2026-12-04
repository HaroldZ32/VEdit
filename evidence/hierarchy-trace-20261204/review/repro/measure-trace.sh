#!/usr/bin/env bash
set -euo pipefail
app=$(realpath "${1:?app}")
fixture=$(realpath "${2:?fixture}")
artifacts=$(realpath "${3:?scratch}")
review=/vedit-build/target/hierarchy-trace-review
input=$review/x11-input
export HOME=$artifacts/home XDG_RUNTIME_DIR=$artifacts/runtime
export XDG_CACHE_HOME=$artifacts/cache XDG_CONFIG_HOME=$artifacts/config XDG_DATA_HOME=$artifacts/data
export VEDIT_NO_STARTUP_WELCOME=1 VEDIT_NO_ENV_AUTOCAPTURE=1 QT_QPA_PLATFORM=xcb
export QT_OPENGL=software LIBGL_ALWAYS_SOFTWARE=1 VEDIT_STARTUP_TRACE=1
export QA_SLANG=/vedit-build/build/slang/out/slang QA_SLANG_RECORD=$artifacts/slang.log
export QA_SLANG_FAIL=$artifacts/fail-trace
server=${QA_SLANG_SERVER:-$review/release-slang-server}
magic=${QA_CACHE_MAGIC:-VDTRACE1}
export PATH=/vedit-build/target/hierarchy-trace-tools/bin:$PATH
state=$artifacts/state
mkdir -m 700 "$HOME" "$XDG_RUNTIME_DIR" "$state"
cat > "$artifacts/slang" <<'SH'
#!/usr/bin/env bash
set -eu
trace=no
ast=no
for arg in "$@"; do
    if [[ $arg == --Mall ]]; then trace=yes; fi
    if [[ $arg == --ast-json ]]; then ast=yes; fi
    if [[ $arg == --version ]]; then exec "$QA_SLANG" "$@"; fi
done
now() {
    local uptime rest
    read -r uptime rest < /proc/uptime
    printf '%s' "$((10 * 10#${uptime/./}))"
}
if [[ $trace == yes ]]; then
    printf 'trace-start ms=%s pid=%d\n' "$(now)" "$$" >> "$QA_SLANG_RECORD"
    if [[ -f $QA_SLANG_FAIL && ! ${QA_CHANGE_FILELIST:-} ]]; then
        printf 'QA fixture deliberately rejected trace analysis\n' >&2
        exit 61
    fi
fi
if [[ $ast == yes && $trace == no ]]; then
    printf 'catalog-start ms=%s pid=%d\n' "$(now)" "$$" >> "$QA_SLANG_RECORD"
fi
"$QA_SLANG" "$@" && rc=0 || rc=$?
if [[ $trace == yes ]]; then
    if [[ -f $QA_SLANG_FAIL && ${QA_CHANGE_FILELIST:-} && $rc == 0 ]]; then
        printf 'QA fixture returned nonzero after producing a real AST\n' >&2
        rc=61
    fi
    printf 'trace-exit ms=%s pid=%d rc=%d\n' "$(now)" "$$" "$rc" >> "$QA_SLANG_RECORD"
fi
exit "$rc"
SH
chmod 700 "$artifacts/slang"
printf '"tools.lsp_backend" = "slang"\n"tools.slang" = "%s"\n"tools.slang_server" = "%s"\n' \
    "$artifacts/slang" "$server" > "$state/settings.toml"
export VEDIT_SLANG=$artifacts/slang
: > "$QA_SLANG_RECORD"
if [[ ${QA_INITIAL_PARTIAL:-} ]]; then
    [[ ${QA_CHANGE_FILELIST:-} ]]
    touch "$QA_SLANG_FAIL"
fi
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
        if (( SECONDS >= deadline )); then
            "$input"
            printf 'window_timeout title=%s\n' "$title" >&2
            return 1
        fi
        sleep 0.02
    done
}
start() {
    local label=$1
    shift
    "$app" --state-dir "$state" --no-session-restore --project "$fixture" "$@" > "$artifacts/$label-app.log" 2>&1 &
    pid=$!
}
stop() {
    "$input" VEdit Control_L+q
    local deadline=$((SECONDS + 8))
    while kill -0 "$pid" 2>/dev/null; do
        if (( SECONDS >= deadline )); then
            printf 'app_exit_timeout\n' >&2
            return 1
        fi
        sleep 0.04
    done
    wait "$pid"
    pid=
}
edit_x=720
position_signal() {
    "$input" VEdit "$edit_x" 114
    sleep 0.08
}
request() {
    local label=$1 key=$2 title=$3 dispatch_at
    position_signal
    if [[ ${QA_CAPTURE:-} ]]; then
        "$input" VEdit screenshot "$artifacts/$label-before.ppm"
    fi
    dispatch_at=$(now)
    "$input" VEdit "Shift_L+$key"
    if ! wait_for_window "$title" 20; then
        "$input" VEdit screenshot "$artifacts/$label-failed.ppm"
        return 1
    fi
    printf '%s dispatch_ms=%s query_visible_ms=%s\n' "$label" "$dispatch_at" "$(($(now) - dispatch_at))"
    if [[ ${QA_CAPTURE:-} ]]; then
        sleep 0.15
        "$input" "$title" screenshot "$artifacts/$label.ppm"
    fi
    "$input" "$title" Escape
    local deadline=$((SECONDS + 2))
    while "$input" "$title" && ((SECONDS < deadline)); do sleep 0.02; done
    sleep 0.55
}
sha256sum "$app" "$QA_SLANG" "$server"
start import "$fixture/project.f" "$fixture/rtl/top.sv"
wait_for_window 'Import Filelist?'
import_at=$(now)
"$input" 'Import Filelist?' 52 150
wait_for_window 'top.sv'
printf 'import dispatch_ms=%s editor_visible_ms=%s\n' "$import_at" "$(($(now) - import_at))"
"$input"
if ! grep -Fq "$fixture/project.f" "$state/project-model.json"; then
    printf 'Project import confirmation did not persist the intended filelist\n' >&2
    exit 1
fi
if [[ ${QA_INITIAL_PARTIAL:-} ]]; then
    deadline=$((SECONDS+20))
    while ! grep -qE '^trace-exit .* rc=61$' "$QA_SLANG_RECORD" && ((SECONDS<deadline)); do sleep 0.05; done
    grep -E '^trace-exit .* rc=61$' "$QA_SLANG_RECORD"
    sleep 0.8
    request partial_load F9 'Show Load Chain'
    shopt -s nullglob
    caches=("$state/signal-trace/"*.v1)
    [[ ${#caches[@]} == 0 ]]
    printf 'partial_graph_queryable=1 partial_graph_persisted=0\n'
    stop
    exit 0
fi
if [[ ${QA_PERSISTENT:-} ]]; then
    deadline=$((SECONDS + ${QA_CACHE_WAIT_SEC:-20}))
    shopt -s nullglob
    caches=("$state/signal-trace/"*.v1)
    while (( ${#caches[@]} == 0 && SECONDS < deadline )); do
        sleep 0.02
        caches=("$state/signal-trace/"*.v1)
    done
    [[ ${#caches[@]} == 1 ]]
    [[ $(head -c 8 "${caches[0]}") == "$magic" ]]
    printf 'cold_cache_visible_ms=%s cache_size=%s\n' "$(($(now) - import_at))" "$(wc -c < "${caches[0]}")"
    sha256sum "${caches[0]}"
else
    sleep 1
fi
request cold_load F9 'Show Load Chain'
request warm_load_1 F9 'Show Load Chain'
request warm_load_2 F9 'Show Load Chain'
request warm_load_3 F9 'Show Load Chain'
awk '/^VmHWM|^VmRSS/{print}' "/proc/$pid/status"
if [[ -r /sys/fs/cgroup/memory.peak ]]; then printf 'container_peak_bytes=%s\n' "$(cat /sys/fs/cgroup/memory.peak)"; fi
stop
printf '\ncompiler after first process\n'
cat "$QA_SLANG_RECORD"
reopen_at=$(now)
start reopen "$fixture/rtl/top.sv"
wait_for_window 'top.sv'
printf 'reopen dispatch_ms=%s editor_visible_ms=%s\n' "$reopen_at" "$(($(now) - reopen_at))"
"$input"
sleep 1
edit_x=436
request reopened_load F9 'Show Load Chain'
request reopened_warm_load F9 'Show Load Chain'
stop
printf '\ncompiler after reopen\n'
cat "$QA_SLANG_RECORD"

if [[ ${QA_INTEGRITY:-} ]]; then
    [[ $fixture == "$artifacts/fixture" && $QA_PERSISTENT == 1 ]]
    cache=${caches[0]}
    cache_hash() { sha256sum "$cache" | cut -d ' ' -f 1; }
    trace_count() { awk '/^trace-start / {count++} END {print count + 0}' "$QA_SLANG_RECORD"; }
    await_cache() {
        local prior=$1 deadline=$((SECONDS + 20))
        while (( SECONDS < deadline )); do
            if [[ $(head -c 8 "$cache") == "$magic" && $(cache_hash) != "$prior" ]]; then return 0; fi
            sleep 0.05
        done
        printf 'timeout_replacing_cache prior=%s\n' "$prior" >&2
        return 1
    }
    initial=$(cache_hash)
    [[ $(trace_count) == 1 ]]
    sed -i 's/\bsink\b/resink/g' "$fixture/rtl/top.sv"
    start changed "$fixture/rtl/top.sv"
    wait_for_window 'top.sv'
    sleep 0.9
    request stale_load F9 'Show Load Chain'
    [[ $(trace_count) == 1 && $(cache_hash) == "$initial" ]]
    printf 'saved_edit_reused trace_starts=%s hash=%s\n' "$(trace_count)" "$initial"

    if [[ ${QA_CHANGE_FILELIST:-} ]]; then
        printf '%s\n' 'module new_module; endmodule' > "$fixture/rtl/new_module.sv"
        printf '%s\n' '../rtl/new_module.sv' >> "$fixture/lists/hierarchy.f"
        sleep 0.45
        [[ $(trace_count) == 1 && $(cache_hash) == "$initial" ]]
        printf 'nested_saved_filelist_edit_reused trace_starts=%s hash=%s\n' "$(trace_count)" "$initial"
    fi
    touch "$QA_SLANG_FAIL"
    "$input" VEdit 62 105
    deadline=$((SECONDS + 6))
    while [[ $(trace_count) != 2 ]] && (( SECONDS < deadline )); do sleep 0.05; done
    [[ $(trace_count) == 2 ]]
    if [[ ${QA_CHANGE_FILELIST:-} ]]; then
        deadline=$((SECONDS + 15))
        while ! grep -Eq '^trace-exit .* rc=61$' "$QA_SLANG_RECORD" && (( SECONDS < deadline )); do sleep 0.05; done
        grep -E '^trace-exit .* rc=61$' "$QA_SLANG_RECORD"
    fi
    sleep 0.6
    if [[ $(cache_hash) != "$initial" ]]; then
        printf 'failed_refresh_unexpectedly_replaced old=%s new=%s\n' "$initial" "$(cache_hash)" >&2
        return_code=1
        exit "$return_code"
    fi
    "$input" VEdit screenshot "$artifacts/failed-refresh-status.ppm"
    request failed_refresh_load F9 'Show Load Chain'
    "$input" VEdit screenshot "$artifacts/failed-query-status.ppm"
    printf 'failed_refresh_retained trace_starts=%s hash=%s\n' "$(trace_count)" "$initial"

    [[ $QA_SLANG_FAIL == "$artifacts/fail-trace" ]]
    rm -- "$QA_SLANG_FAIL"
    "$input" VEdit 62 105
    await_cache "$initial"
    [[ $(trace_count) == 3 ]]
    rebuilt=$(cache_hash)
    sleep 0.4
    request refreshed_load F9 'Show Load Chain'
    printf 'explicit_refresh_replaced trace_starts=%s hash=%s\n' "$(trace_count)" "$rebuilt"
    stop

    [[ $cache == "$state/signal-trace/"*.v1 ]]
    printf 'invalid-qa-cache' > "$cache"
    corrupt=$(cache_hash)
    start corrupt "$fixture/rtl/top.sv"
    wait_for_window 'top.sv'
    await_cache "$corrupt"
    [[ $(trace_count) == 4 ]]
    sleep 0.4
    request recovered_load F9 'Show Load Chain'
    printf 'invalid_cache_rebuilt trace_starts=%s hash=%s\n' "$(trace_count)" "$(cache_hash)"
    stop
    printf '\ncompiler after integrity cases\n'
    cat "$QA_SLANG_RECORD"

    folder_state=$artifacts/folder-state
    mkdir -m 700 "$folder_state"
    cp "$state/settings.toml" "$folder_state/settings.toml"
    state=$folder_state
    before_folder=$(wc -l < "$QA_SLANG_RECORD")
    start folder_only "$fixture/rtl/top.sv"
    wait_for_window 'top.sv'
    sleep 0.8
    position_signal
    "$input" VEdit Shift_L+F9
    sleep 0.6
    if "$input" 'Show Load Chain'; then printf 'unexpected_folder_only_trace_dialog=1\n'; exit 1; fi
    [[ ! -d $state/signal-trace && $(wc -l < "$QA_SLANG_RECORD") == "$before_folder" ]]
    printf 'folder_only no_launch=1 no_saved_trace=1 no_trace_dialog=1\n'
    stop
fi
