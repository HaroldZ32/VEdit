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
export VEDIT_REPRO_REAL_SERVER=$review/release-slang-server QA_CADENCE_WIRE=$artifact/wire.jsonl
export PYTHONPATH=/vedit-build/evidence/slang-svn-history/reproduce PYTHONDONTWRITEBYTECODE=1
mkdir -m 700 "$HOME" "$XDG_RUNTIME_DIR" "$state"
sed -i '1a\  wire qa_cadence_token;' "$fixture/rtl/chain16.sv"
cat > "$artifact/slang-server" <<'SH'
#!/usr/bin/env bash
exec python3 -B /vedit-build/target/hierarchy-trace-review/cadence-wire.py "$@"
SH
chmod 700 "$artifact/slang-server"
printf '"tools.lsp_backend" = "slang"\n"tools.slang_server" = "%s"\n' "$artifact/slang-server" > "$state/settings.toml"
sha256sum "$app" "$VEDIT_SLANG" "$VEDIT_REPRO_REAL_SERVER"
saved=$(sha256sum "$fixture/rtl/chain16.sv")
now() {
    local uptime rest
    read -r uptime rest < /proc/uptime
    printf '%s' "$((10 * 10#${uptime/./}))"
}
wait_for_window() {
    local title=$1 deadline=$((SECONDS + 20))
    while ! "$input" "$title"; do
        if (( SECONDS >= deadline )); then "$input"; printf 'window_timeout=%s\n' "$title"; return 1; fi
        sleep 0.05
    done
}
"$app" --state-dir "$state" --no-session-restore --project "$fixture" "$fixture/project.f" "$fixture/rtl/chain16.sv" > "$artifact/app.log" 2>&1 &
pid=$!
trap 'kill "$pid" 2>/dev/null || true; wait "$pid" 2>/dev/null || true' EXIT
wait_for_window 'Import Filelist?'
"$input" 'Import Filelist?' 52 150
wait_for_window 'chain16.sv'
settle_deadline=$((SECONDS + 60))
while ! grep -q 'slang.setBuildFile' "$QA_CADENCE_WIRE" 2>/dev/null; do
    if (( SECONDS >= settle_deadline )); then printf 'project_build_not_seen\n'; exit 1; fi
    sleep 0.05
done
sleep "${QA_SETTLE_SEC:-6}"
"$input" VEdit 728 114
"$input" VEdit Home
"$input" VEdit End
"$input" VEdit screenshot "$artifact/clean.ppm"
wire_base=$(wc -l < "$QA_CADENCE_WIRE")
printf 'steady_state_wire_events=%s\n' "$wire_base"
wire_diag() {
    awk -v after="$1" -v value="$2" '
      /"method":"textDocument\/publishDiagnostics"/ && $0 ~ "\"expected_semicolon\":" value {
          split($0, parts, /[:,]/); if (parts[2] + 0 >= after) { print parts[2]; exit }
      }' "$QA_CADENCE_WIRE"
}
wire_send() {
    awk -v after="$1" '
      /"method":"textDocument\/didChange"/ {
          split($0, parts, /[:,]/); if (parts[2] + 0 >= after) { print parts[2]; exit }
      }' "$QA_CADENCE_WIRE"
}
gutter_red() { "$input" VEdit red 588 106 19 15; }
wait_response() {
    local sent=$1 expect=$2 label=$3 deadline=$((SECONDS + 20)) pixel_num=0 event= ui= hits=0
    while (( SECONDS < deadline )); do
        pixel_num=$(gutter_red)
        if [[ -z $event ]]; then event=$(wire_diag "$sent" "$expect"); fi
        if [[ -n $event ]] && { [[ $expect == true && $pixel_num -gt 12 ]] || [[ $expect == false && $pixel_num -le 12 ]]; }; then
            hits=$((hits + 1))
            if ((hits == 1)); then ui=$(now); fi
            if ((hits >= 2)); then break; fi
        else
            hits=0
            ui=
        fi
        sleep 0.025
    done
    local change latest
    change=$(wire_send "$sent")
    latest=
    if [[ -n $ui ]]; then
        latest=$(awk -v after="$sent" -v before="$((ui+10))" -v value="$expect" '
          /"method":"textDocument\/publishDiagnostics"/ && $0 ~ "\"expected_semicolon\":" value {
              split($0, parts, /[:,]/); if (parts[2] + 0 >= after && parts[2] + 0 <= before) last=parts[2]
          } END {print last}' "$QA_CADENCE_WIRE")
    fi
    printf '%s expected_semicolon=%s wire_ms=%s ui_ms=%s gutter_red=%s key_to_didchange_ms=%s didchange_to_first_payload_ms=%s first_payload_to_ui_ms=%s key_to_latest_payload_at_paint_ms=%s\n' \
        "$label" "$expect" "${event:+$((event-sent))}" "${ui:+$((ui-sent))}" "$pixel_num" \
        "${change:+$((change-sent))}" "${event:+${change:+$((event-change))}}" \
        "${ui:+${event:+$((ui-event))}}" "${latest:+$((latest-sent))}"
    if [[ -z $event ]]; then "$input" VEdit screenshot "$artifact/$label-missing-wire.ppm"; return 1; fi
}
for index in $(seq 1 "${QA_SAMPLES:-6}"); do
    started=$(now)
    "$input" VEdit BackSpace
    wait_response "$started" true "error_$index"
    if ((index == 1)); then "$input" VEdit screenshot "$artifact/dirty.ppm"; fi
    started=$(now)
    "$input" VEdit semicolon
    wait_response "$started" false "clear_$index"
    sleep 0.15
done
burst_started=$(now)
for ((index=0; index<10; index++)); do
    "$input" VEdit BackSpace
    "$input" VEdit semicolon
    sleep 0.05
done
started=$(now)
printf 'rapid_typing_duration_ms=%s\n' "$((started-burst_started))"
"$input" VEdit BackSpace
wait_response "$started" true rapid_final_error
started=$(now)
"$input" VEdit semicolon
wait_response "$started" false rapid_clear
"$input" VEdit screenshot "$artifact/corrected.ppm"
menu_base=$(wc -l < "$QA_CADENCE_WIRE")
if [[ ${QA_MENU_RESPONSIVENESS:-} ]]; then
    for index in 1 2 3; do
        "$input" VEdit 728 114
        "$input" VEdit End
        edit_at=$(now)
        "$input" VEdit BackSpace
        sleep 0.2
        menu_at=$(now)
        "$input" VEdit 205 11
        deadline=$((SECONDS + 3))
        while (( SECONDS < deadline )); do
            if "$input" | awk -v prev=1280 '$4 > 120 && $4 < prev && $2 >= 150 && $2 <= 300 && $3 < 32 && $5 > 70 { shown=1 } END {exit !shown}'; then
                printf 'menu_%s key_to_menu_click_ms=%s click_to_popup_ms=%s\n' "$index" "$((menu_at-edit_at))" "$(($(now)-menu_at))"
                break
            fi
            sleep 0.02
        done
        if (( SECONDS >= deadline )); then printf 'menu_%s popup_not_observed\n' "$index"; fi
        "$input" --active Escape
        "$input" VEdit 728 114
        "$input" VEdit End
        "$input" VEdit semicolon
        sleep 1.5
    done
fi
[[ $(sha256sum "$fixture/rtl/chain16.sv") == "$saved" ]]
printf 'original_saved_hdl_unchanged=1; no Save commands dispatched\n'
awk -v base="$wire_base" -v end="$menu_base" 'NR > base && NR <= end { print }' "$QA_CADENCE_WIRE" > "$artifact/steady-wire.jsonl"
for method in textDocument/didChange textDocument/didSave slang.setBuildFile initialize; do
    printf 'steady_wire %s=%s\n' "$method" "$(grep -cF "\"method\":\"$method\"" "$artifact/steady-wire.jsonl" || true)"
done
kill "$pid"
wait "$pid" 2>/dev/null || true
trap - EXIT
