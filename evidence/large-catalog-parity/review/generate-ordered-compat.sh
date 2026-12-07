#!/usr/bin/env bash
set -euo pipefail
if (( $# != 1 )); then
    printf 'usage: %s <new-directory>\n' "$0" >&2
    exit 2
fi
mkdir -- "$1"
cd -- "$1"
mkdir -p lists/deeper include
printf '%s\n' '-f lists/root.f' > top.f
printf '%s\n' '../prefix.sv' '-f deeper/config.f' > lists/root.f
printf '%s\n' '../../top.sv' '../../leaf.sv' '-f late-flags.f' > lists/deeper/config.f
printf '%s\n' '+define+QA_LATE_ENABLE=1' '+incdir+../../include' > lists/deeper/late-flags.f
printf '`define QA_ORDERED_WIDTH 8\n' > prefix.sv
printf '`define QA_LOCAL_MASK 8\x27hff\n' > include/mask.svh
cat > top.sv <<'EOF'
module qa_compat_top(input logic data);
  qa_compat_leaf u_leaf(.data(data));
endmodule
EOF
cat > leaf.sv <<'EOF'
`ifdef QA_ORDERED_WIDTH
`ifdef QA_LATE_ENABLE
`include "mask.svh"
module qa_compat_leaf(input logic data);
  wire [`QA_ORDERED_WIDTH-1:0] bits;
  assign bits = {`QA_ORDERED_WIDTH{data}} & `QA_LOCAL_MASK;
endmodule
`endif
`endif
EOF
