#!/usr/bin/env bash
set -euo pipefail
mkdir -- "${1:?new fixture directory}"
cd -- "$1"
library_extension=${2:-sv}
case "$library_extension" in sv|v) ;; *) exit 2 ;; esac
mkdir -p lists/sub rtl inc lib libdir edits
printf '%s\n' '-f lists/root.f' > top.f
printf '%s\n' '../rtl/prefix.sv' '-f sub/files.f' > lists/root.f
printf '%s\n' '../../rtl/qa_top.sv' '../../rtl/stable_payload.sv' '../../rtl/ordered_payload.sv' '../../rtl/guard_payload.sv' '+incdir+../../inc' '+define+QA_GLOBAL=1' '-v ../../lib/explicit.v' '-y ../../libdir' > lists/sub/files.f
if [[ "$library_extension" == sv ]]; then
    printf '%s\n' '+libext+.sv' >> lists/sub/files.f
fi
printf '`define QA_ORDERED 1\n`define QA_HIDE_GUARD 1\n' > rtl/prefix.sv
cat > rtl/qa_top.sv <<'EOF'
module qa_top(input logic a);
  plain_child u_plain(.a(a));
endmodule
EOF
cat > rtl/stable_payload.sv <<'EOF'
module plain_child(input logic a);
endmodule
EOF
cat > rtl/guard_payload.sv <<'EOF'
`ifndef QA_HIDE_GUARD
module guard_child(input logic a);
endmodule
`endif
EOF
cat > rtl/ordered_payload.sv <<'EOF'
`ifdef QA_ORDERED
`include "declared.svh"
`endif
EOF
cat > inc/declared.svh <<'EOF'
`ifdef QA_GLOBAL
module ordered_child(input logic a);
  ordered_leaf u_leaf(.a(a));
endmodule
module ordered_leaf(input logic a);
endmodule
`endif
EOF
cat > lib/explicit.v <<'EOF'
module v_child(input wire a);
endmodule
module v_second(input wire a);
endmodule
EOF
cat > "libdir/y_child.$library_extension" <<'EOF'
module y_child(input wire a);
endmodule
EOF
cat > rtl/decoy_child.sv <<'EOF'
module decoy_child(input logic a);
endmodule
EOF
cat > edits/ordered.sv <<'EOF'
module qa_top(input logic a);
  ordered_child u_order(.a(a), .bad_order(a));
endmodule
EOF
cat > edits/guard.sv <<'EOF'
module qa_top(input logic a);
  guard_child u_guard(.a(a), .bad_guard(a));
endmodule
EOF
cat > edits/mixed.sv <<'EOF'
module qa_top(input logic a);
  guard_child u_guard(.a(a), .bad_guard(a));
  ordered_child u_order(.a(a), .bad_order(a));
  missing_child u_missing(.a(a));
endmodule
EOF
cat > edits/mixed_aliases.sv <<'EOF'
module qa_top(input logic a);
  guard_child u_guard(.a(a), .bad_guard(a));
  ordered_child u_order(.a(a), .bad_order(a));
  ordered_leaf u_leaf(.a(a), .bad_leaf(a));
  missing_child u_missing(.a(a));
endmodule
EOF
cat > edits/scope.sv <<'EOF'
module qa_top(input logic a);
  plain_child u_plain(.a(a), .bad_plain(a));
  decoy_child u_decoy(.a(a));
  missing_child u_missing(.a(a));
endmodule
EOF
cat > edits/libraries.sv <<'EOF'
module qa_top(input logic a);
  v_child u_v(.a(a), .bad_v(a));
  y_child u_y(.a(a), .bad_y(a));
endmodule
EOF
cat > edits/library_aliases.sv <<'EOF'
module qa_top(input logic a);
  v_child u_v(.a(a), .bad_v(a));
  v_second u_second(.a(a), .bad_second(a));
  y_child u_y(.a(a), .bad_y(a));
endmodule
EOF
