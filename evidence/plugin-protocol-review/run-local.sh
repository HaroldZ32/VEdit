#!/usr/bin/env bash
set -euo pipefail
shopt -s nullglob inherit_errexit

harness=$(dirname -- "$(realpath -- "$0")")
worktree=$(git -C "$harness" rev-parse --show-toplevel)
mode=${VEDIT_REVIEW_MODE:-all}
case "$mode" in
    all|author|centos-author|peers|transport|smoke|offline-smoke) ;;
    *) printf 'Unknown review mode: %s\n' "$mode" >&2; exit 2 ;;
esac
artifacts=$(realpath -- "${1:?Usage: run-local.sh ARTIFACT_DIR}")
resolution=1440x900

if [[ ${VEDIT_REVIEW_XVFB:-} != active ]]; then
    export VEDIT_REVIEW_XVFB=active
    exec xvfb-run -a -s "-screen 0 ${resolution}x24 -nolisten tcp" bash "$0" "$artifacts"
fi

mkdir -p -- "$worktree/target"
scratch=$(mktemp -d "$worktree/target/vedit-protocol-review.XXXXXXXX")
editor_pid=''
container=''
container_runtime=''
relay_pid=''
report=${VEDIT_REVIEW_EVIDENCE:-}
if [[ -z $report && $mode != smoke && $mode != offline-smoke ]]; then
    report="$harness/runs"
fi
if [[ -n $report ]]; then
    mkdir -p -- "$report"
    report=$(mktemp -d "$(realpath -- "$report")/$mode.XXXXXXXX")
    printf 'Raw GUI and wire evidence %s\n' "$report"
fi

cleanup() {
    local status=$?
    trap - EXIT
    if [[ -n $container ]]; then
        docker stop --time 2 "$container" >/dev/null || true
    fi
    if [[ -n $relay_pid ]]; then
        kill "$relay_pid" 2>/dev/null || true
        wait "$relay_pid" 2>/dev/null || true
    fi
    if [[ -n $editor_pid ]] && kill -0 "$editor_pid" 2>/dev/null; then
        kill "$editor_pid" 2>/dev/null || true
        wait "$editor_pid" 2>/dev/null || true
    fi
    if [[ -n $report ]]; then
        local files=("$scratch"/*.editor.log "$scratch"/*.trace.jsonl "$scratch"/*.proof.png)
        if ((${#files[@]} > 0)); then cp -- "${files[@]}" "$report/"; fi
        if ((status != 0)) && [[ -f $scratch/screen.png ]]; then
            cp -- "$scratch/screen.png" "$report/failure.png"
        fi
    fi
    if ((status != 0)); then
        local log
        for log in "$scratch"/*.editor.log; do
            printf '\n%s\n' "$(basename -- "$log")" >&2
            awk '/PLUGIN|error|Error/ {print}' "$log" >&2
        done
    fi
    local resolved
    resolved=$(realpath -- "$scratch")
    if [[ $resolved == "$scratch" && $resolved == "$worktree"/target/vedit-protocol-review.???????? ]]; then
        cd "$worktree"
        chmod -R u+w -- "$resolved"
        rm -rf -- "$resolved"
    fi
    exit "$status"
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

single() {
    if (($# != 1)); then
        printf 'Expected one artifact, found %d: %s\n' "$#" "$*" >&2
        return 1
    fi
    printf '%s\n' "$1"
}

appimage=$(single "$artifacts"/VEdit-*-x86_64.AppImage)
sha256sum "$appimage"
if [[ $mode == all ]]; then
    bash "$worktree/scripts/ci-qt6.sh" release-assets "$artifacts"
fi
cd "$scratch"
"$appimage" --appimage-extract > appimage-extract.log
app="$scratch/squashfs-root/AppRun"
cc -std=c11 -Wall -Wextra -Werror "$harness/x11-input.c" -o "$scratch/x11-input" -lX11 -l:libXtst.so.6
input="$scratch/x11-input"

export QT_QPA_PLATFORM=xcb VEDIT_NO_ENV_AUTOCAPTURE=1 VEDIT_STARTUP_TRACE=1
unset VEDIT_HOST_XDG_DATA_HOME VEDIT_HOST_XDG_CONFIG_HOME VEDIT_HOST_XDG_CACHE_HOME
unset VEDIT_PLUGIN_PATH VEDIT_PLUGIN_EXEC

profile() {
    local name=$1
    export HOME="$scratch/$name/home" XDG_DATA_HOME="$scratch/$name/data"
    export XDG_CONFIG_HOME="$scratch/$name/config" XDG_CACHE_HOME="$scratch/$name/cache"
    export XDG_STATE_HOME="$scratch/$name/state" XDG_RUNTIME_DIR="$scratch/$name/runtime"
    export VEDIT_PROTOCOL_TEST_TRACE="$scratch/$name.trace.jsonl"
    mkdir -p -- "$HOME" "$XDG_DATA_HOME" "$XDG_CONFIG_HOME" "$XDG_CACHE_HOME" "$XDG_STATE_HOME"
    install -d -m 700 -- "$XDG_RUNTIME_DIR"
    root="$XDG_DATA_HOME/vedit/plugins"
}

vepk() { "$app" --vepk "$@"; }

start() {
    local label=$1
    shift
    local command=("$app" --state-dir "$scratch/state-$label" --no-session-restore "$@")
    if [[ -n $container ]]; then
        command=(docker exec -e HOME -e XDG_DATA_HOME -e XDG_CONFIG_HOME -e XDG_CACHE_HOME
            -e XDG_STATE_HOME -e "XDG_RUNTIME_DIR=$container_runtime" -e VEDIT_PROTOCOL_TEST_TRACE
            "$container" "${command[@]}")
    fi
    "${command[@]}" > "$scratch/$label.editor.log" 2>&1 &
    editor_pid=$!
}

assert_alive() {
    kill -0 "$editor_pid" 2>/dev/null
}

capture() {
    ffmpeg -v error -nostdin -y -f x11grab -video_size "$resolution" -framerate 25 \
        -i "$DISPLAY" -frames:v 1 -threads 1 "$scratch/screen.png"
    tesseract "$scratch/screen.png" stdout --psm 11 tsv > "$scratch/screen.tsv" 2>/dev/null
}

locate_once() {
    local label=$1 max_y=${2:-900} min_y=${3:-0}
    awk -F '\t' -v label="$label" -v max_y="$max_y" -v min_y="$min_y" '
        BEGIN { words = split(tolower(label), target, " ") }
        $1 == 5 && $8 >= min_y && $8 < max_y {
            line = $2 FS $3 FS $4 FS $5
            if (line != last) { count = 0; last = line }
            ++count
            text[count] = tolower($12)
            gsub(/^[^[:alnum:]]+|[^[:alnum:]]+$/, "", text[count])
            x[count] = $7
            y[count] = $8 + int($10 / 2)
            right[count] = $7 + $9
            if (count < words) next
            first = count - words + 1
            for (i = 1; i <= words; ++i) {
                if (target[i] != text[first + i - 1]) break
            }
            if (i > words) { print int((x[first] + right[count]) / 2), y[count]; exit }
        }' "$scratch/screen.tsv"
}

locate() {
    local deadline=$((SECONDS + 20)) position
    while ((SECONDS < deadline)); do
        assert_alive
        capture
        position=$(locate_once "$@")
        if [[ -n $position ]]; then
            printf '%s\n' "$position"
            return
        fi
        sleep 0.25
    done
    printf 'Visible editor label timed out: %s\n' "$1" >&2
    awk -F '\t' '$1 == 5 {printf "%s ", $12} END {print ""}' "$scratch/screen.tsv" >&2
    return 1
}

click() {
    local x y position
    position=$(locate "$@")
    read -r x y <<< "$position"
    "$input" click "$x" "$y"
}

project_action() {
    click Project 35
    click "$1" 700 25
    printf 'X11 Project menu selected %s\n' "$1"
}

await_file() {
    local file=$1 timeout=$2 deadline
    deadline=$((SECONDS + timeout))
    while ((SECONDS < deadline)); do
        assert_alive
        if [[ -s $file ]]; then return; fi
        sleep 0.3
    done
    printf 'Timed out waiting for %s\n' "$(basename -- "$file")" >&2
    return 1
}

close_editor() {
    "$input" close
    local deadline=$((SECONDS + 12))
    while assert_alive && ((SECONDS < deadline)); do sleep 0.2; done
    if assert_alive; then
        echo 'Editor did not exit after a WM_DELETE_WINDOW event' >&2
        return 1
    fi
    wait "$editor_pid"
    editor_pid=''
}

start_offline_container() {
    local image=${VEDIT_REVIEW_IMAGE:-docker.m.daocloud.io/library/centos:7}
    local auth=${XAUTHORITY:?xvfb-run must provide an Xauthority file}
    local plugins_writable=${1:-false}
    local plugin_mount="type=bind,src=$root,dst=$root"
    if [[ $plugins_writable == false ]]; then plugin_mount+=,readonly; fi
    local display_number=${DISPLAY#:}
    [[ $display_number =~ ^[0-9]+$ ]]
    local display_socket="/tmp/.X11-unix/X$display_number"
    local relay_socket="$scratch/xcb/X$display_number"
    mkdir -- "$scratch/xcb"
    mkdir -p -- "$root"
    install -m 600 -- "$auth" "$scratch/review.xauth"
    (cd "$scratch/xcb" && exec socat "UNIX-LISTEN:X$display_number,fork,mode=0600" "UNIX-CONNECT:$display_socket") \
        2> "$scratch/x11-relay.log" &
    relay_pid=$!
    for attempt in {1..30}; do
        if [[ -S $relay_socket ]]; then break; fi
        sleep 0.1
    done
    [[ -S $relay_socket ]]
    container=$(docker run --rm --detach --pull never --network none \
        --hostname "$(hostname)" --mount "type=bind,src=$scratch,dst=$scratch" \
        --mount "type=bind,src=$scratch/squashfs-root,dst=$scratch/squashfs-root,readonly" \
        --mount "$plugin_mount" \
        --mount "type=bind,src=$scratch/xcb,dst=/tmp/.X11-unix,readonly" \
        --env DISPLAY --env "XAUTHORITY=$scratch/review.xauth" --env QT_QPA_PLATFORM \
        --env VEDIT_NO_ENV_AUTOCAPTURE --env VEDIT_STARTUP_TRACE \
        --entrypoint /bin/sleep "$image" infinity)
    [[ $(docker inspect --format '{{.HostConfig.NetworkMode}}' "$container") == none ]]
    docker inspect --format '{{json .Mounts}}' "$container" |
        jq -e --arg app "$scratch/squashfs-root" --arg plugins "$root" --argjson writable "$plugins_writable" '
            any(.[]; .Destination == $app and (.RW | not)) and
            any(.[]; .Destination == $plugins and .RW == $writable)' >/dev/null
    docker inspect --format 'Offline Docker image {{.Image}} with network {{.HostConfig.NetworkMode}}' "$container"
    printf 'AppDir bind is read-only; isolated plugin root writable=%s\n' "$plugins_writable"
    docker exec "$container" getconf GNU_LIBC_VERSION
    container_runtime=$(docker exec "$container" mktemp -d /tmp/vedit-review.XXXXXXXX)
    [[ $container_runtime == /tmp/vedit-review.???????? ]]
}

smoke() {
    profile smoke
    if [[ $mode == offline-smoke ]]; then start_offline_container; fi
    local fixture="$scratch/smoke/fixture.sv"
    printf 'A😀B\nReview editor focus\n' > "$fixture"
    start smoke "$fixture"
    click Project 35
    "$input" focus
    "$input" key Escape
    click 'Review editor focus'
    "$input" key Control_L Home
    "$input" key Shift_L Right
    "$input" key z
    "$input" key Control_L s
    local deadline=$((SECONDS + 5))
    until grep -Fxq 'z😀B' "$fixture"; do
        assert_alive
        if ((SECONDS >= deadline)); then
            echo 'The real editor did not save the X11-driven selection replacement' >&2
            return 1
        fi
        sleep 0.2
    done
    close_editor
    echo 'PASS packaged xcb startup, real X11 Project menu input, selection, save, and clean close'
}

source "$harness/peer-checks.sh"
source "$harness/transport-checks.sh"

case "$mode" in
    smoke|offline-smoke) smoke ;;
    peers) peer_checks ;;
    author) author_checks ;;
    centos-author) centos_author_checks ;;
    transport) transport_checks ;;
    all) peer_checks; author_checks; transport_checks ;;
esac
