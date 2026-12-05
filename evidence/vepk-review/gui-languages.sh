#!/usr/bin/env bash
set -euo pipefail

input=$1
work=$(mktemp -d /tmp/vedit-language-review.XXXXXX)
cd "$work"
sha256sum "$input/VEdit-0.6.3-x86_64.AppImage"
"$input/VEdit-0.6.3-x86_64.AppImage" --appimage-extract > extract.log
app="$work/squashfs-root/AppRun"
export QT_QPA_PLATFORM=xcb VEDIT_NO_ENV_AUTOCAPTURE=1 VEDIT_STARTUP_TRACE=1
export JDK_JAVA_OPTIONS='-XX:ActiveProcessorCount=2 -XX:+UseSerialGC -Xms32m -Xmx384m'
export HOME="$work/home" XDG_DATA_HOME="$work/data" XDG_CACHE_HOME="$work/cache"
unset VEDIT_HOST_XDG_DATA_HOME VEDIT_PLUGIN_PATH VEDIT_PLUGIN_EXEC
mkdir -p "$HOME" "$XDG_DATA_HOME" "$XDG_CACHE_HOME"
root="$XDG_DATA_HOME/vedit/plugins"
pid=''

cleanup() {
    local status=$?
    if [[ -n "$pid" ]] && kill -0 "$pid" 2>/dev/null; then
        kill "$pid" 2>/dev/null || true
        wait "$pid" 2>/dev/null || true
    fi
    if ((status != 0)); then
        for log in "$work"/*.editor.log; do
            if [[ -f "$log" ]]; then cat "$log"; fi
        done
        if [[ -f "$work/screen.png" ]]; then
            tesseract "$work/screen.png" stdout --psm 11 >&2 || true
        fi
    fi
    exit "$status"
}
trap cleanup EXIT

vepk() { "$app" --vepk "$@"; }
install() {
    local id=$1
    vepk install "$input/vedit-$id-1.0.0-linux-x86_64.vepk"
    chmod -R u-w "$root/$id"
    test ! -w "$root/$id"
}
start() {
    local label=$1 project=$2
    "$app" --state-dir "$work/state-$label" --project "$project" --no-session-restore > "$work/$label.editor.log" 2>&1 &
    pid=$!
}
locate() {
    local label=$1 max_y=$2 deadline=$((SECONDS + $3)) position
    until ((SECONDS >= deadline)); do
        import -window root "$work/screen.png"
        tesseract "$work/screen.png" stdout --psm 11 tsv > "$work/screen.tsv" 2>/dev/null
        position=$(awk -F '\t' -v label="$label" -v max_y="$max_y" '
            $1 == 5 && $8 < max_y {
                key = $2 FS $3 FS $4 FS $5
                if (!(key in text)) {
                    x[key] = $7 + int($9 / 2)
                    y[key] = $8 + int($10 / 2)
                }
                text[key] = text[key] (key in text ? " " : "") $12
                if (index(text[key], label)) { print x[key], y[key]; exit }
            }
        ' "$work/screen.tsv")
        if [[ -n "$position" ]]; then printf '%s\n' "$position"; return; fi
        kill -0 "$pid"
        sleep 0.7
    done
    printf 'VEdit GUI marker timed out: %s\n' "$label" >&2
    return 1
}
click() {
    local x y position
    position=$(locate "$1" "$2" 20)
    read -r x y <<< "$position"
    xdotool mousemove "$x" "$y" click 1
}
action() {
    click Project 26
    click "$1" 700
    printf 'CLICK Project → %s\n' "$1"
}
close_editor() {
    xdotool key ctrl+q
    for attempt in {1..50}; do
        if ! kill -0 "$pid" 2>/dev/null; then
            wait "$pid"
            pid=''
            return
        fi
        sleep 0.2
    done
    echo 'VEdit did not exit after Ctrl+Q' >&2
    return 1
}

live_process() {
    local line state
    read -r line 2>/dev/null < "/proc/$1/stat" || return 1
    state=${line##*) }
    [[ $state != Z\ * ]]
}

install scala
mkdir "$work/scala-stop"
cat > "$work/scala-stop/Main.scala" <<SCALA
@main def waitForStop() = {
  java.nio.file.Files.writeString(java.nio.file.Path.of("$work/scala-stop/runtime.pid"), ProcessHandle.current().pid().toString)
  println("VEDITGUIWAITING")
  Thread.sleep(120000)
}
SCALA
start scala-stop "$work/scala-stop"
action 'Run Scala Project'
deadline=$((SECONDS + 90))
until [[ -s "$work/scala-stop/runtime.pid" ]] || ((SECONDS >= deadline)); do
    kill -0 "$pid"
    sleep 1
done
test -s "$work/scala-stop/runtime.pid"
scala_pid=$(< "$work/scala-stop/runtime.pid")
[[ $scala_pid =~ ^[1-9][0-9]*$ ]]
live_process "$scala_pid"
printf 'GUI Run started Scala JVM PID %s\n' "$scala_pid"
action 'Stop Scala Run'
deadline=$((SECONDS + 15))
while live_process "$scala_pid" && ((SECONDS < deadline)); do sleep 0.25; done
if live_process "$scala_pid"; then echo 'Scala process survived GUI Stop' >&2; exit 1; fi
printf 'GUI Stop terminated Scala JVM PID %s\n' "$scala_pid"
grep -F 'PLUGIN loaded id=scala' "$work/scala-stop.editor.log"
close_editor

for id in spinalhdl chisel; do
    install "$id"
    project="$work/project-$id"
    cp -R "$root/$id/example" "$project"
    chmod -R u+w "$project"
    case "$id" in
        spinalhdl) output="$project/rtl/Counter.v" ;;
        chisel) output="$project/rtl/Counter.sv" ;;
    esac
    test ! -e "$output"
    start "$id" "$project"
    action 'Run Scala Project'
    deadline=$((SECONDS + 180))
    until [[ -s "$output" ]] || ((SECONDS >= deadline)); do
        kill -0 "$pid"
        sleep 1
    done
    test -s "$output"
    sha256sum "$output"
    grep -F "PLUGIN loaded id=$id kind=resources" "$work/$id.editor.log"
    close_editor
    chmod -R u+w "$root/$id"
    vepk remove "$id"
done
printf 'PASS native xcb editor Run, Stop and both offline RTL providers\n'
