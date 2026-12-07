#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
if (( $# < 5 || $# > 6 )); then
    printf 'usage: %s <new-directory> <core-module-count> <nested-module-count> <lanes-per-module> <clean|partial|both-error> [masked|no-local-macro]\n' "$0" >&2
    exit 2
fi
root=$1
core_arg=$2
nested_arg=$3
lanes_arg=$4
mode=$5
mask=${6:-unmasked}
if [[ $mask != unmasked && $mask != masked && $mask != no-local-macro ]] || [[ $mask != unmasked && $mode != clean ]]; then
    printf 'macro controls require clean mode\n' >&2
    exit 2
fi
for count in "$core_arg" "$nested_arg" "$lanes_arg"; do
    if [[ ! $count =~ ^(0|[1-9][0-9]{0,4})$ ]]; then
        printf 'invalid count: %s\n' "$count" >&2
        exit 2
    fi
done
core=$((core_arg - 1))
nested=$nested_arg
lanes=$lanes_arg
if (( core < 3 || nested < 1 || lanes < 1 )) || [[ $mode != clean && $mode != partial && $mode != both-error ]]; then
    printf 'need >=4 core modules, >=1 nested module, >=1 lane and a valid mode\n' >&2
    exit 2
fi
mkdir -- "$root"
cd -- "$root"
mkdir -p rtl/{core,nested} filesets include library
cat >top.f <<'EOF'
# VEdit resolves relative entries from the filelist that contains them.
-f filesets/project.f
EOF
cat >filesets/project.f <<'EOF'
+incdir+../include
-f recurse.f
EOF
cat >filesets/recurse.f <<'EOF'
-f core.f
-f nested-group.f
-v ../library/qa_library.sv
EOF
cat >filesets/nested-group.f <<'EOF'
+define+QA_LATE_FLAG=1
-f nested.f
EOF
printf '`define QA_WIDTH 8\n' >include/qa_width.svh
cat >library/qa_library.sv <<'EOF'
module qa_library(input logic [7:0] data);
  logic [7:0] dout;
  assign dout = ~data;
endmodule
EOF
printf 'library/qa_library.sv\n' >expected-library.txt
printf 'include\n' >expected-include.txt
printf 'QA_LATE_FLAG=1\n' >expected-define.txt
if [[ $mask == masked ]]; then
    printf '+define+QA_LOCAL_GUARD=1\n' >>filesets/nested-group.f
    printf 'QA_LOCAL_GUARD=1\n' >>expected-define.txt
fi

emit_instance() {
    local child=$1 instance=$2 guard=$3
    printf '  %s %s(.data(data));\n' "$child" "$instance"
    printf '%s\t%s\t%s\t%s\t%s\n' "$name" "$instance" "$child" "$file" "$guard" >&4
}

emit_group() {
    local group=$1 count=$2
    local index child_index idx name child file guard
    for (( index=0; index<count; index++ )); do
        printf -v idx '%04d' "$index"
        name="qa_${group}_${idx}"
        file="rtl/$group/$name.sv"
        printf '../%s\n' "$file" >&3
        printf '%s\t%s\n' "$name" "$file" >>expected-modules.tsv
        guard=always
        if [[ $group == nested ]]; then guard=independent; fi
        {
            if [[ $name == qa_core_0000 && $mask == unmasked ]]; then
                printf '`define QA_LOCAL_GUARD\n'
            fi
            if [[ $group == nested ]]; then
                printf '`ifndef QA_LOCAL_GUARD\n`ifdef QA_LATE_FLAG\n'
            fi
            printf '`include "qa_width.svh"\nmodule %s(input logic [`QA_WIDTH-1:0] data);\n' "$name"
            for child_index in "$((2 * index + 1))" "$((2 * index + 2))"; do
                if (( child_index < count )); then
                    printf -v child 'qa_%s_%04d' "$group" "$child_index"
                    emit_instance "$child" "u_$child" "$guard"
                fi
            done
            if [[ $group == core ]] && (( index == (count - 1) / 2 )); then
                if [[ $mode == clean ]]; then printf '`ifndef QA_LOCAL_GUARD\n'; fi
                emit_instance qa_nested_0000 u_nested independent
                if [[ $mode == clean ]]; then printf '`endif\n'; fi
            fi
            if [[ $group == core ]] && (( index == count - 1 )); then
                emit_instance qa_library u_library always
            fi
            if [[ $name == qa_core_0000 && $mode == both-error ]]; then
                printf '  qa_absent u_absent(.data(data));\n'
            fi
            printf '  for (genvar lane=0; lane<%s; lane++) begin : g_lane\n' "$lanes"
            printf '    wire [`QA_WIDTH-1:0] q;\n    assign q = data ^ 8\x27(lane);\n  end\nendmodule\n'
            if [[ $group == nested ]]; then printf '`endif\n`endif\n'; fi
        } >"$file"
    done
}

: >expected-modules.tsv
: >expected-edges.tsv
emit_group core "$core" 3>filesets/core.f 4>>expected-edges.tsv
emit_group nested "$nested" 3>filesets/nested.f 4>>expected-edges.tsv
printf 'qa_library\tlibrary/qa_library.sv\n' >>expected-modules.tsv
awk '{sub(/^\.\.\//, ""); print}' filesets/core.f filesets/nested.f >expected-files.txt
independent_extra=$nested
ordered_extra=0
if [[ $mask == masked ]]; then independent_extra=0; fi
if [[ $mask == no-local-macro ]]; then ordered_extra=$nested; fi
printf 'ordered_modules=%d\nordered_edges=%d\nindependent_modules=%d\nindependent_edges=%d\nlanes=%d\nmode=%s\nmask=%s\n' \
    "$((core+ordered_extra+1))" "$((core+ordered_extra))" "$((core+independent_extra+1))" "$((core+independent_extra))" "$lanes" "$mode" "$mask" | tee expected-counts.txt
