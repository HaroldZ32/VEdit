#!/usr/bin/env bash
set -euo pipefail

read -r frame
id=$(jq -er '.params.pluginId' <<< "$frame")
initialize_id=$(jq -cer '.id' <<< "$frame")
trace="$(dirname -- "${VEDIT_PROTOCOL_TEST_TRACE:?}")/$id.trace.jsonl"
record() { printf '%s\n' "$1" >> "$trace"; }
request() {
    local correlation=$1 method=$2 params=$3
    jq -cn --arg id "$correlation" --arg method "$method" --argjson params "$params" \
        '{jsonrpc:"2.0",id:$id,method:$method,params:$params}'
}
receive_ok() {
    local correlation=$1 response
    read -r response
    jq -e --arg id "$correlation" '.id == $id and has("result") and (has("error") | not)' <<< "$response" >/dev/null
}
reply() {
    local correlation=$1 result=$2
    jq -cn --argjson id "$correlation" --argjson result "$result" '{jsonrpc:"2.0",id:$id,result:$result}'
}
child() {
    sleep 90 </dev/null >/dev/null 2>&1 &
    jq -cn --argjson pid "$$" --argjson child "$!" '{kind:"processes",pid:$pid,child:$child}' >> "$trace"
}

case "$id" in
    negative-eof)
        record '{"kind":"truncated"}'
        printf '%s' '{"jsonrpc":"2.0"'
        exit 0 ;;
    negative-oversized)
        child
        dd if=/dev/zero bs=1048577 count=1 status=none
        printf '\n'
        wait ;;
    negative-timeout)
        request register command.register '{"id":"probe","title":"Timeout Probe"}'
        receive_ok register
        request create dock.create '{"id":"test","title":"Timeout Dock","controls":[]}'
        receive_ok create
        child
        wait ;;
    negative-errors)
        printf '%s' '{"jsonrpc":"2.0","id":"split"'
        sleep 0.12
        printf '%s\n' ',"method":"unknown.fixture","params":{}}' '{' \
            '{"jsonrpc":"2.0","method":"editor.open","params":{"path":false},"id":9007199254740991}'
        for response_num in 1 2 3; do
            read -r response
            jq -c '. as $rpc | {kind:"errorResponse",id:$rpc.id,code:$rpc.error.code}' <<< "$response" >> "$trace"
        done
        reply "$initialize_id" '{"protocolVersion":1}' ;;
    negative-crash)
        request register command.register '{"id":"show","title":"Show Crash Probe"}'
        receive_ok register
        request create dock.create '{"id":"test","title":"Crash Probe Dock","controls":[
            {"id":"start","type":"button","text":"Start Crash Tool"},
            {"id":"crash","type":"button","text":"Crash Fixture"}]}'
        receive_ok create
        child
        reply "$initialize_id" '{"protocolVersion":1}' ;;
    negative-shutdown)
        child
        reply "$initialize_id" '{"protocolVersion":1}' ;;
    *) exit 2 ;;
esac

while read -r frame; do
    method=$(jq -r '.method // ""' <<< "$frame")
    case "$method" in
        command.invoked)
            request show dock.show '{"id":"test"}' ;;
        dock.activated)
            case $(jq -r '.params.controlId' <<< "$frame") in
                start)
                    tool_script='sleep 90 </dev/null >/dev/null 2>&1 &
                        descendant=$!
                        printf "%s %s\n" "$$" "$descendant" > "$1"
                        wait "$descendant"'
                    params=$(jq -cn --arg script "$tool_script" --arg pids "$trace.tool-pids" '
                        {program:"/bin/bash",args:["-c",$script,"review-tool",$pids]}')
                    request start tool.run "$params" ;;
                crash)
                    record '{"kind":"crashClicked"}'
                    kill -KILL "$$" ;;
            esac ;;
        editor.projectChanged)
            if [[ $id == negative-errors ]]; then
                request bad-active editor.open '{"path":false}'
            fi ;;
        '')
            if [[ $id == negative-errors ]] && jq -e '.id == "bad-active"' <<< "$frame" >/dev/null; then
                jq -c '{kind:"errorResponse",id,code:.error.code}' <<< "$frame" >> "$trace"
            elif [[ $id == negative-crash ]] && jq -e '.id == "start"' <<< "$frame" >/dev/null; then
                jq -ce '{kind:"toolStarted",id:(.result.id | strings | select(length > 0))}' <<< "$frame" >> "$trace"
            fi ;;
        shutdown)
            record '{"kind":"shutdownReceived"}'
            reply "$(jq -cer '.id' <<< "$frame")" null
            exit 0 ;;
    esac
done
