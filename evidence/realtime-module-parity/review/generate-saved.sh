#!/usr/bin/env bash
set -euo pipefail
qa=$(cd -- "$(dirname -- "$0")" && pwd -P)
fixture=${1:?new fixture directory}
scenario=${2:?ordered, mixed, or param}
bash "$qa/generate.sh" "$fixture" v
case "$scenario" in
    ordered)
        cat > "$fixture/rtl/qa_top.sv" <<'EOF'
module qa_top(input logic a);
`ifdef QA_GLOBAL
  ordered_child u_order(.a(a), .bad_saved(a));
`endif
endmodule
EOF
        awk '{sub(/bad_saved/,"bad_after");print}' "$fixture/rtl/qa_top.sv" > "$fixture/edits/existing_reference.sv"
        ;;
    mixed)
        cat > "$fixture/rtl/qa_top.sv" <<'EOF'
module qa_top(input logic a);
  guard_child u_guard(.a(a));
  ordered_child u_order(.a(a));
  missing_child u_missing(.a(a));
endmodule
EOF
        cp -- "$fixture/edits/mixed.sv" "$fixture/edits/existing_reference.sv"
        ;;
    param)
        cat > "$fixture/rtl/qa_top.sv" <<'EOF'
module qa_top #(parameter bit USE = 1)(input logic a);
  if (USE) begin : g_active
    ordered_child u_order(.a(a), .bad_saved(a));
  end
endmodule
EOF
        cat > "$fixture/rtl/qa_driver.sv" <<'EOF'
module qa_driver(input logic a);
  qa_top #(.USE(0)) u_active(.a(a));
endmodule
EOF
        printf '%s\n' '../../rtl/qa_driver.sv' >> "$fixture/lists/sub/files.f"
        awk '{sub(/bad_saved/,"bad_after");print}' "$fixture/rtl/qa_top.sv" > "$fixture/edits/existing_reference.sv"
        ;;
    *) exit 2 ;;
esac
