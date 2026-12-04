#!/usr/bin/env bash
# Drive a real LSP binary or AppDir wrapper through edits in a registered build.
set -euo pipefail
export LC_ALL=C
server=$(realpath -e -- "${1:?usage: verify-live-build.sh SLANG_SERVER}")
fixture=$(mktemp -d /tmp/vedit-slang-server-probe.XXXXXXXX)
cleanup() {
    if [[ "$fixture" == /tmp/vedit-slang-server-probe.* && $(realpath -e -- "$fixture") == "$fixture" ]]; then
        rm -rf -- "$fixture"
    fi
}
trap cleanup EXIT
parent=$'module top;\n  child u();\nendmodule\n'
printf '%s' "$parent" > "$fixture/top.sv"
printf '\140ifdef VEDIT_TEST_CHILD\nmodule child; endmodule\n\140endif\n' > "$fixture/child.sv"
printf '+define+VEDIT_TEST_CHILD\ntop.sv\nchild.sv\n' > "$fixture/build.f"
root_uri="file://$fixture"
parent_uri="$root_uri/top.sv"

mkdir -p "$fixture/home"
coproc lsp { cd "$fixture" && HOME="$fixture/home" exec "$server"; }
lsp_pid=$lsp_PID
exec {from_server}<&"${lsp[0]}" {to_server}>&"${lsp[1]}"

send() {
    local payload=$1
    printf 'Content-Length: %d\r\n\r\n%s' "${#payload}" "$payload" >&"$to_server"
}

read_frame() {
    local line length=
    while IFS= read -r -t 15 -u "$from_server" line; do
        line=${line%$'\r'}
        [[ -n "$line" ]] || break
        case "$line" in 'Content-Length: '*) length=${line#Content-Length: } ;; esac
    done
    [[ "$length" =~ ^[0-9]+$ ]] && IFS= read -r -N "$length" -t 15 -u "$from_server" reply
}

expect() {
    local filter=$1
    for ((attempt = 0; attempt < 64; ++attempt)); do
        read_frame || return 1
        if jq -e '.method != null and .id != null' >/dev/null <<< "$reply"; then
            send "$(jq -c '{jsonrpc:"2.0",id,result:null}' <<< "$reply")"
        elif jq -e --arg uri "$parent_uri" "$filter" >/dev/null <<< "$reply"; then
            jq -c 'del(.result.capabilities)' <<< "$reply"
            return 0
        fi
    done
    return 1
}

change() {
    send "$(jq -nc --arg uri "$parent_uri" --argjson version "$1" --arg text "$2" \
        '{jsonrpc:"2.0",method:"textDocument/didChange",params:{textDocument:{$uri,$version},contentChanges:[{$text}]}}')"
}

send "$(jq -nc --arg rootUri "$root_uri" \
    '{jsonrpc:"2.0",id:1,method:"initialize",params:{$rootUri,capabilities:{}}}')"
expect '.id == 1 and .result != null'
send '{"jsonrpc":"2.0","method":"initialized","params":{}}'
send "$(jq -nc --arg build "$fixture/build.f" \
    '{jsonrpc:"2.0",id:2,method:"workspace/executeCommand",params:{command:"slang.setBuildFile",arguments:[$build]}}')"
expect '.id == 2 and has("result")'
send "$(jq -nc --arg uri "$parent_uri" --arg text "$parent" \
    '{jsonrpc:"2.0",method:"textDocument/didOpen",params:{textDocument:{$uri,$text,languageId:"systemverilog",version:1}}}')"

# First prove a real unknown module still reaches the live buffer.
diags='.method == "textDocument/publishDiagnostics" and .params.uri == $uri'
change 2 $'module top;\n  missing_from_build u();\nendmodule\n'
expect "$diags and any(.params.diagnostics[]; .message == \"unknown module 'missing_from_build'\")"
# Restore the build-backed name in a different unsaved buffer and require the clear.
change 3 "$parent"$'\n'
expect "$diags"
jq -e '(.params.diagnostics | length) == 0' >/dev/null <<< "$reply"

send '{"jsonrpc":"2.0","id":3,"method":"shutdown","params":null}'
expect '.id == 3'
send '{"jsonrpc":"2.0","method":"exit","params":null}'
wait "$lsp_pid"
printf 'PASS: real missing module diagnosed, then unsaved registered macro-controlled module resolved\n'
