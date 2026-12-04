#!/usr/bin/env bash
set -euo pipefail
root=${1:?fixture root}
review=/vedit-build/target/hierarchy-trace-review
bash "$review/make-hierarchy.sh" "$root"
printf '%s\n' "+define+QA_NESTED=37" >> "$root/lists/hierarchy.f"
printf '%s\n' 'package qa_types;' '  typedef struct packed {logic flag;} bit_t;' 'endpackage' > "$root/rtl/types.sv"
printf '%s\n' 'interface qa_bus;' '  logic payload;' '  modport client(input payload);' 'endinterface' > "$root/rtl/qa_iface.sv"
printf '%s\n' 'module new_child(input wire incoming); endmodule' > "$root/rtl/new_child.sv"
printf '%s\n' 'module sibling_only(input wire incoming); endmodule' > "$root/rtl/sibling_only.sv"
printf '%s\n' '../rtl/qa_iface.sv' '../rtl/new_child.sv' '../rtl/sibling_only.sv' >> "$root/lists/hierarchy.f"
cat > "$root/rtl/active.sv" <<'SV'
module first_active(input wire incoming);
  wire q;
  `include "settings.svh"
  qa_bus interface_instance();
  chain00 immediate(.incoming(incoming));
`ifdef QA_FILELIST
`ifdef QA_CONFIG
`ifdef QA_NESTED
  true_missing_active_d394 absent();
`endif
`endif
`endif
endmodule
module second_active(input wire incoming);
  leaf002 peer(.incoming(incoming));
endmodule
SV
printf '%s\n' 'module true_missing_active_d394; endmodule' > "$root/excluded/unimported_decoy.sv"
printf '%s\n' '../rtl/active.sv' >> "$root/lists/hierarchy.f"
cat > "$root/rtl/top.sv" <<'SV'
module top(input wire incoming);
  first_active first(.incoming(incoming));
  second_active second(.incoming(incoming));
  sibling_only unrelated(.incoming(incoming));
endmodule
SV
printf '%s\n' 'amended_sources=4198 active=active.sv active_modules=2 explicit_children=chain00,leaf002 expected_prerequisites=types.sv,qa_iface.sv,inc/settings.svh excluded_primary=chain01,leaf4159,sibling_only,unimported_decoy.sv dirty_child=new_child.sv'
