#!/usr/bin/env bash
set -euo pipefail
if (( $# != 1 )); then
    printf 'usage: %s <new-directory>\n' "$0" >&2
    exit 2
fi
mkdir -- "$1"
cd -- "$1"
mkdir -p lists/deeper include rtl/nested
printf '%s\n' '-f lists/root.f' > top.f
printf '%s\n' '../prefix.sv' '-f deeper/config.f' > lists/root.f
printf '%s\n' '../../rtl/nested/qa_nested_0002.sv' '../../rtl/nested/qa_nested_0005.sv' \
    '../../rtl/nested/qa_nested_0006.sv' '-f late-flags.f' > lists/deeper/config.f
printf '%s\n' '+define+QA_LATE_ENABLE=1' '+incdir+../../include' > lists/deeper/late-flags.f
printf '`define QA_ORDERED_WIDTH 8\n' > prefix.sv
printf '`define QA_LOCAL_MASK 8\x27hff\n' > include/mask.svh
cat >rtl/nested/qa_nested_0002.sv <<'EOF'
module qa_nested_0002(input logic [7:0] data);
  qa_nested_0005 u_left(.data(data));
  qa_nested_0006 u_right(.data(data));
endmodule
EOF
for module in qa_nested_0005 qa_nested_0006; do
    {
        printf '`ifdef QA_ORDERED_WIDTH\n`ifdef QA_LATE_ENABLE\n`include "mask.svh"\n'
        printf 'module %s(input logic [`QA_ORDERED_WIDTH-1:0] data);\n' "$module"
        printf '  wire [`QA_ORDERED_WIDTH-1:0] bits;\n  assign bits = data & `QA_LOCAL_MASK;\nendmodule\n'
        printf '`endif\n`endif\n'
    } >"rtl/nested/$module.sv"
done
