#!/usr/bin/env bash
set -euo pipefail

app=$1
work=$(mktemp -d)
cd "$work"
printf 'module fixture; endmodule\n' > fixture.sv
unset VEDIT_PLUGIN_PATH
export QT_QPA_PLATFORM=xcb
"$app/AppRun" "$work/fixture.sv" > editor.log 2>&1 &
pid=$!

cleanup() {
    local status=$?
    if kill -0 "$pid" 2>/dev/null; then
        kill "$pid" 2>/dev/null || true
        wait "$pid" 2>/dev/null || true
    fi
    cat editor.log
    exit "$status"
}
trap cleanup EXIT

locate() {
    local label=$1 max_y=${2:-900} min_y=${3:-0} min_x=${4:-0} position
    local deadline=$((SECONDS + 20))
    until ((SECONDS >= deadline)); do
        import -window root screen.png
        tesseract screen.png stdout --psm 11 tsv > screen.tsv 2>/dev/null
        position=$(awk -F '\t' -v label="$label" -v max_y="$max_y" -v min_y="$min_y" -v min_x="$min_x" '
            $1 == 5 && $7 >= min_x && $8 >= min_y && $8 < max_y {
                line = $2 FS $3 FS $4 FS $5
                if (!(line in text)) {
                    x[line] = $7 + int($9 / 2)
                    y[line] = $8 + int($10 / 2)
                }
                text[line] = text[line] (line in text ? " " : "") $12
                if (index(text[line], label)) {
                    print x[line], y[line]
                    exit
                }
            }
        ' screen.tsv)
        if [[ -n $position ]]; then
            printf '%s\n' "$position"
            return
        fi
        kill -0 "$pid"
        sleep 0.2
    done
    printf 'Text not found on the VEdit window: %s\n' "$label" >&2
    tesseract screen.png stdout --psm 11 >&2
    return 1
}

click() {
    local x y position
    position=$(locate "$@")
    read -r x y <<< "$position"
    xdotool mousemove "$x" "$y" click 1
}

expect_panel_text() {
    local panel=$1 text=$2 title_x title_y position
    position=$(locate "$panel")
    read -r title_x title_y <<< "$position"
    locate "$text" "$((title_y + 75))" "$((title_y + 8))" "$((title_x - 40))" >/dev/null
    printf '%s displayed %s\n' "$panel" "$text"
}

click Project 26
click 'Show C++ Panel'
expect_panel_text 'C++ Plugin' 'command invoked'
click Project 26
click 'Show Rust Panel'
expect_panel_text 'Rust Plugin' 'command invoked'
click 'Acknowledge'
expect_panel_text 'Rust Plugin' 'button clicked'

for id in cpp-panel rust-panel; do
    grep -Fq "PLUGIN loaded id=$id" editor.log
done
xdotool key ctrl+q
for attempt in {1..40}; do
    if ! kill -0 "$pid" 2>/dev/null; then
        wait "$pid"
        echo 'Native packaged VEdit exited successfully'
        exit 0
    fi
    sleep 0.25
done
echo 'VEdit did not exit after Ctrl+Q' >&2
exit 1
