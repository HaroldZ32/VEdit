# Sourced by run-local.sh.

trace_wait() {
    local expression=$1 deadline=$((SECONDS + 20))
    while ((SECONDS < deadline)); do
        assert_alive
        if [[ -s $VEDIT_PROTOCOL_TEST_TRACE ]] &&
            jq -e -s "any(.[]; $expression)" "$VEDIT_PROTOCOL_TEST_TRACE" >/dev/null 2>&1; then
            return
        fi
        sleep 0.15
    done
    printf 'Timed out waiting for peer trace %s\n' "$expression" >&2
    return 1
}

trace_control() {
    trace_wait ".kind == \"control\" and .id == \"$1\" and .value == $2"
}

peer_gui() {
    local language=$1 title=$2
    local id="protocol-$language" fixture
    profile "$id"
    fixture="$scratch/$id/fixture.sv"
    printf 'A😀B\nReview editor focus\n' > "$fixture"
    vepk install "$scratch/$id.vepk"
    start "$id" "$fixture"
    trace_wait '.kind == "editor.projectChanged" and .projectRoot == null'
    trace_wait '.kind == "editor.activeChanged" and (.path | endswith("/fixture.sv"))'
    project_action "Show Protocol $title"
    trace_wait '.kind == "command" and .id == "show"'
    locate "Protocol $title" >/dev/null
    locate Opened >/dev/null
    cp -- "$scratch/screen.png" "$scratch/$id.proof.png"
    click Ping
    trace_control ping null
    click 'Review input'
    "$input" focus
    "$input" key Control_L a
    for letter in r e v i e w; do "$input" key "$letter"; done
    "$input" key Return
    trace_control input '"review"'
    click top
    trace_control hierarchy '"top"'
    "$input" key Right
    "$input" key Down
    trace_control hierarchy '"child"'
    click sample
    trace_control table '"sample"'

    click 'Run Probe'
    trace_control run null
    trace_wait '.kind == "tool.exited" and .status == "exited" and .exitCode == 0'
    click 'Run Long Probe'
    trace_control run-long null
    trace_wait '.kind == "tool.output" and .stream == "stdout" and (.text | contains("waiting"))'
    click 'Stop Probe'
    trace_control stop null
    trace_wait '.kind == "tool.stop.accepted"'
    trace_wait '.kind == "tool.exited" and .status == "cancelled" and .exitCode == null'

    click 'Review editor focus'
    "$input" focus
    "$input" key Control_L Home
    "$input" key Shift_L Right
    click 'Edit Fixture'
    trace_control edit null
    trace_wait '.kind == "editor.getSelection" and .text == "A" and .range.start.line == 0 and .range.start.column == 0 and .range.end.line == 0 and .range.end.column == 1'
    trace_wait '.kind == "editor.getText" and .text == "😀"'
    trace_wait '.kind == "editor.replaceText.conflict" and .code == -32002'
    trace_wait '.kind == "editor.replaceSelection"'
    trace_wait '.kind == "editor.replaceText"'
    trace_wait '.kind == "editor.open"'
    printf 'A😀B\nReview editor focus\n' | cmp - "$fixture"
    click 'Review editor focus'
    "$input" key Control_L s
    trace_wait '.kind == "editor.saved" and (.path | endswith("/fixture.sv"))'
    printf 'ZΩB\nReview editor focus\n' | cmp - "$fixture"
    grep -F "PLUGIN loaded id=$id" "$scratch/$id.editor.log"
    close_editor

    jq -e -s '
        def chunks($id; $stream):
            [.[] | select(.kind == "tool.output" and .id == $id and .stream == $stream) | .text] | join("");
        [.[] | select(.kind == "tool.started") | .id] as $jobs |
        all(.[]; .kind != "error") and ($jobs | length == 2 and (unique | length == 2)) and
        chunks($jobs[0]; "stdout") == "peer stdout\n" and chunks($jobs[0]; "stderr") == "peer stderr\n" and
        chunks($jobs[1]; "stdout") == "peer waiting\n" and
        any(.[]; .kind == "tool.exited" and .id == $jobs[0] and .status == "exited") and
        any(.[]; .kind == "tool.exited" and .id == $jobs[1] and .status == "cancelled")' \
        "$VEDIT_PROTOCOL_TEST_TRACE" >/dev/null
    jq -S -c -s '[.[] | select(.kind | IN("command", "control", "editor.projectChanged",
        "editor.activeChanged", "editor.context", "editor.getSelection", "editor.getText",
        "editor.replaceText.conflict", "editor.replaceSelection", "editor.replaceText", "editor.open",
        "tool.stop.accepted", "tool.exited", "editor.saved")) |
        if .kind == "tool.exited" then del(.id)
        elif .kind | IN("editor.activeChanged", "editor.saved") then .path |= (split("/") | last)
        elif .kind == "editor.context" then .activePath |= (split("/") | last)
        else . end]' "$VEDIT_PROTOCOL_TEST_TRACE" > "$scratch/$id.normalized.json"
    printf 'PASS %s packaged GUI, editor selection/range/save, both tool streams and cancellation\n' "$title"
}

peer_checks() {
    local stage="$scratch/staged-protocol-peers"
    bash "$worktree/tests/plugin-protocol/stage.sh" "$stage"
    local language
    for language in python rust; do
        vepk pack "$stage/protocol-$language" "$scratch/protocol-$language.vepk"
        vepk validate "$scratch/protocol-$language.vepk"
        sha256sum "$scratch/protocol-$language.vepk"
    done
    peer_gui python Python
    peer_gui rust Rust
    cmp "$scratch/protocol-python.normalized.json" "$scratch/protocol-rust.normalized.json"
    echo 'PASS the Python and Rust peers produced identical normalized action and editor traces'
}

assert_public_catalog() {
    local archive=$1 listing catalog
    listing="$scratch/$(basename -- "$archive").entries"
    tar -tzf "$archive" > "$listing"
    if grep -Ei '(^|/)(plugin_v1\.h|vedit-plugin-(sys|api))(/|$)|\.(so|a)$' "$listing"; then
        printf 'Native plugin interface remains in %s\n' "$archive" >&2
        return 1
    fi
    catalog=$(awk '/\/protocol\/v1\.json$/ {print}' "$listing")
    [[ -n $catalog && $catalog != *$'\n'* ]]
    tar -xOzf "$archive" "$catalog" | cmp - "$worktree/protocol/v1.json"
}

refute_native_loader() {
    local test_root="$scratch/native-rejection" marker legacy id staged
    mkdir -p -- "$test_root"
    marker="$test_root/dso-constructor-invoked"
    export VEDIT_REVIEW_NATIVE_MARKER="$marker"
    cc -x c -fPIC -shared -Wall -Wextra -Werror -o "$test_root/legacy.so" - <<'C'
#include <stdio.h>
#include <stdlib.h>

__attribute__((constructor)) static void mark_library_load(void) {
    const char *path = getenv("VEDIT_REVIEW_NATIVE_MARKER");
    if (path != NULL) {
        FILE *marker = fopen(path, "w");
        if (marker != NULL) {
            fputs("loaded\n", marker);
            fclose(marker);
        }
    }
}

const void *vedit_plugin_query_v1(void) { return NULL; }
C
    for legacy in old-schema native-schema; do
        id="legacy-$legacy"
        staged="$root/$id"
        mkdir -p -- "$staged"
        cp -- "$test_root/legacy.so" "$staged/legacy.so"
        if [[ $legacy == old-schema ]]; then
            jq -n --arg id "$id" '{id:$id,name:"Legacy ABI",abi:1,library:"legacy.so"}' > "$staged/plugin.json"
        else
            jq -n --arg id "$id" '{schema:2,id:$id,name:"Legacy ABI",version:"1.0.0",
                target:"linux-x86_64",runtime:"vedit-linux-x86_64-v1",dependencies:[],
                abi:1,library:"legacy.so"}' > "$staged/plugin.json"
        fi
        if vepk pack "$staged" "$test_root/$id.vepk" > "$test_root/$id.log" 2>&1; then
            printf 'Pack accepted the withdrawn native manifest %s\n' "$id" >&2
            return 1
        fi
        grep -Ei 'abi|library|schema' "$test_root/$id.log"
    done
    staged="$root/empty-contract"
    mkdir -- "$staged"
    jq -n '{schema:2,id:"empty-contract",name:"Empty Contract",version:"1.0.0",
        target:"linux-x86_64",runtime:"vedit-linux-x86_64-v1",dependencies:[]}' > "$staged/plugin.json"
    if vepk pack "$staged" "$test_root/empty-contract.vepk" > "$test_root/empty-contract.log" 2>&1; then
        echo 'Pack accepted a manifest with neither executable nor contribution' >&2
        return 1
    fi
    grep -Ei 'entrypoint|contribution' "$test_root/empty-contract.log"
    start legacy-rejection
    locate Project 35 >/dev/null
    close_editor
    [[ ! -e $marker ]]
    grep -F 'legacy-old-schema' "$scratch/legacy-rejection.editor.log"
    grep -F 'legacy-native-schema' "$scratch/legacy-rejection.editor.log"
    grep -E 'PLUGIN rejected id=empty-contract.*(entrypoint|contribution)' "$scratch/legacy-rejection.editor.log"
    if grep -E 'PLUGIN loaded id=(legacy-|empty-contract)' "$scratch/legacy-rejection.editor.log"; then return 1; fi
    echo 'PASS packaged CLI and live discovery reject empty manifests and both native manifest forms before opening their DSO'
}

centos_author_checks() {
    local template work_dir="$scratch/centos-template"
    template=$(single "$artifacts"/vedit-plugin-template-*-linux-x86_64.tar.gz)
    sha256sum "$template"
    profile centos-author
    mkdir -- "$work_dir"
    tar -xzf "$template" -C "$work_dir"
    work_dir+=/vedit-plugin-template
    start_offline_container true
    docker exec -e HOME -e XDG_DATA_HOME -e XDG_CONFIG_HOME -e XDG_CACHE_HOME \
        "$container" /bin/bash -c '
        set -euo pipefail
        app=$1
        sources=$2
        package="$sources/hello-panel.vepk"
        printf "System python "; python --version 2>&1
        if command -v python3 >/dev/null; then exit 2; fi
        printf "System python3 absent with standard PATH\n"
        "$app" --vepk pack "$sources/plugin" "$package"
        "$app" --vepk validate "$package"
        "$app" --vepk install "$package"
        /bin/sh -n "$XDG_DATA_HOME/vedit/plugins/hello-panel/bin/plugin"
        sha256sum "$package"
        echo "PASS CentOS 7 AppRun pack, validate, install and installed entrypoint syntax"
        ' sh "$app" "$work_dir"
    start centos-author
    project_action 'Show Hello Panel'
    locate 'Panel opened' >/dev/null
    click 'Say Hello'
    locate 'Hello from VEdit' >/dev/null
    cp -- "$scratch/screen.png" "$scratch/centos-hello-panel.proof.png"
    grep -F 'PLUGIN loaded id=hello-panel' "$scratch/centos-author.editor.log"
    docker exec "$container" /bin/sh -c '
        for maps in /proc/[0-9]*/maps; do
            if grep -Fq "$1" "$maps" 2>/dev/null; then
                pid=${maps%/maps}
                printf "PASS live Hello Panel PID %s maps %s\n" "${pid##*/}" "$1"
                exit 0
            fi
        done
        exit 1
    ' sh "$scratch/squashfs-root/usr/lib/vhdl/python/bin/python3.12"
    close_editor
    echo 'PASS CentOS 7 GUI switched from Panel opened to Hello from VEdit and exited normally'
}

author_checks() {
    local sdk template work_dir="$scratch/author-checkout"
    sdk=$(single "$artifacts"/vedit-plugin-sdk-*-linux-x86_64.tar.gz)
    template=$(single "$artifacts"/vedit-plugin-template-*-linux-x86_64.tar.gz)
    sha256sum "$sdk" "$template"
    assert_public_catalog "$sdk"
    assert_public_catalog "$template"
    profile author
    mkdir -- "$work_dir"
    tar -xzf "$template" -C "$work_dir"
    (
        cd "$work_dir/vedit-plugin-template"
        bash build.sh check
        bash build.sh pack "$scratch/squashfs-root"
        vepk validate dist/packages/hello-panel.vepk
        vepk install dist/packages/hello-panel.vepk
    )
    start author
    project_action 'Show Hello Panel'
    locate 'Panel opened' >/dev/null
    click 'Say Hello'
    locate 'Hello from VEdit' >/dev/null
    cp -- "$scratch/screen.png" "$scratch/hello-panel.proof.png"
    grep -F 'PLUGIN loaded id=hello-panel' "$scratch/author.editor.log"
    close_editor
    refute_native_loader
    echo 'PASS the clean author archive built and installed its sole template and opened its real editor dock'
}
