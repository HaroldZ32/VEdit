# Sourced by run-local.sh.

process_live() {
    local line state
    [[ $1 =~ ^[1-9][0-9]*$ ]] || return 2
    read -r line 2>/dev/null < "/proc/$1/stat" || return 1
    state=${line##*) }
    [[ $state != Z\ * ]]
}

expect_process_exit() {
    local pid=$1 deadline=$((SECONDS + 10))
    [[ $pid =~ ^[1-9][0-9]*$ ]]
    while process_live "$pid" && ((SECONDS < deadline)); do sleep 0.2; done
    if process_live "$pid"; then
        printf 'Fixture process %s survived session cleanup\n' "$pid" >&2
        return 1
    fi
}

process_group() {
    local line state parent pgrp rest
    read -r line < "/proc/$1/stat"
    read -r state parent pgrp rest <<< "${line##*) }"
    [[ $pgrp =~ ^[1-9][0-9]*$ ]]
    printf '%s\n' "$pgrp"
}

processes_disappear() {
    local trace=$1 pid child_pid
    pid=$(jq -ser 'map(select(.kind == "processes"))[0].pid' "$trace")
    child_pid=$(jq -ser 'map(select(.kind == "processes"))[0].child' "$trace")
    expect_process_exit "$pid"
    expect_process_exit "$child_pid"
}

pack_transport_fixture() {
    local id=$1 directory="$scratch/transport-fixtures/$1"
    mkdir -p -- "$directory/bin"
    install -m 755 -- "$harness/transport-peer.sh" "$directory/bin/plugin"
    jq -n --arg id "$id" '{schema:2,id:$id,name:$id,version:"1.0.0",
        target:"linux-x86_64",runtime:"vedit-linux-x86_64-v1",dependencies:[],
        entrypoint:"bin/plugin"}' > "$directory/plugin.json"
    vepk pack "$directory" "$scratch/$id.vepk"
    vepk install "$scratch/$id.vepk"
}

transport_checks() {
    profile transport
    local id crash_trace="$scratch/negative-crash.trace.jsonl"
    local shutdown_trace="$scratch/negative-shutdown.trace.jsonl"
    for id in negative-crash negative-eof negative-errors negative-oversized negative-shutdown negative-timeout; do
        pack_transport_fixture "$id"
    done
    start transport
    for id in negative-eof negative-errors negative-oversized negative-timeout; do
        await_file "$scratch/$id.trace.jsonl" 25
    done
    processes_disappear "$scratch/negative-oversized.trace.jsonl"
    processes_disappear "$scratch/negative-timeout.trace.jsonl"
    VEDIT_PROTOCOL_TEST_TRACE="$scratch/negative-errors.trace.jsonl" trace_wait '.id == "bad-active"'
    jq -e -s '[.[] | select(.kind == "errorResponse") | {id,code}] | sort_by(.code) ==
        ([{id:"split",code:-32601},{id:null,code:-32700},
            {id:9007199254740991,code:-32004},{id:"bad-active",code:-32602}] | sort_by(.code))' \
        "$scratch/negative-errors.trace.jsonl" >/dev/null
    grep -F 'PLUGIN loaded id=negative-errors' "$scratch/transport.editor.log"
    if grep -E 'PLUGIN loaded id=negative-(timeout|oversized|eof)' "$scratch/transport.editor.log"; then
        echo 'The editor activated a failed session' >&2
        return 1
    fi

    project_action 'Show Crash Probe'
    locate 'Crash Probe Dock' >/dev/null
    click 'Start Crash Tool'
    VEDIT_PROTOCOL_TEST_TRACE="$crash_trace" trace_wait '.kind == "toolStarted"'
    await_file "$crash_trace.tool-pids" 20
    local tool_pid tool_child group endpoint
    read -r tool_pid tool_child < "$crash_trace.tool-pids"
    process_live "$tool_pid"
    process_live "$tool_child"
    group=$(process_group "$tool_pid")
    [[ $(process_group "$tool_child") == "$group" ]]
    endpoint=$(jq -ser 'map(select(.kind == "processes"))[0].pid' "$crash_trace")
    [[ $(process_group "$endpoint") != "$group" ]]
    printf 'Before crash, peer-owned tool PID %s and child PID %s were live in process group %s\n' \
        "$tool_pid" "$tool_child" "$group"
    click 'Crash Fixture'
    VEDIT_PROTOCOL_TEST_TRACE="$crash_trace" trace_wait '.kind == "crashClicked"'
    processes_disappear "$crash_trace"
    expect_process_exit "$tool_pid"
    expect_process_exit "$tool_child"
    echo 'After crash, both the endpoint and its separately grouped tool and tool child had stopped'
    click Project 35
    capture
    if [[ -n $(locate_once 'Show Crash Probe' 700 25) || -n $(locate_once 'Timeout Probe' 700 25) ||
          -n $(locate_once 'Crash Probe Dock') ]]; then
        echo 'An expired plugin still owns a menu item or dock' >&2
        return 1
    fi
    "$input" key Escape
    close_editor
    grep -Fx '{"kind":"shutdownReceived"}' "$shutdown_trace"
    processes_disappear "$shutdown_trace"
    echo 'PASS split/coalesced RPC, invalid JSON, unknown/invalid request, oversize, EOF, startup timeout, crash rollback, and cooperative shutdown with descendant cleanup'
}
