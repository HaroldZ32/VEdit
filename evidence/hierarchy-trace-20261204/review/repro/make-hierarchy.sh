#!/usr/bin/env bash
set -euo pipefail
root=${1:?fixture root}
fanout=${QA_FANOUT:-160}
declarations=${QA_DECLARATIONS:-64}
mkdir "$root"
mkdir "$root"/{rtl,lists,inc,excluded}
printf '%s\n' '[project]' 'defines = ["QA_CONFIG"]' > "$root/vedit.toml"
printf '%s\n' 'rtl/top.sv' '-F lists/design.f' > "$root/project.f"
printf '%s\n' '+define+QA_FILELIST' '+incdir+../inc' '../rtl/types.sv' '-F hierarchy.f' > "$root/lists/design.f"
printf '%s\n' 'package qa_types; typedef logic bit_t; endpackage' > "$root/rtl/types.sv"
printf '%s\n' '`ifdef QA_FILELIST' '`ifdef QA_CONFIG' '  qa_types::bit_t from_build;' '`endif' '`endif' > "$root/inc/settings.svh"
printf '%s\n' 'module top(input logic source, output wire sink);' '  wire probe_net;' '  assign probe_net = source;' '  assign sink = probe_net;' '  chain00 first(.incoming(probe_net));' 'endmodule' > "$root/rtl/top.sv"
for ((index = 0; index < 32; index++)); do
    printf -v unit 'chain%02d' "$index"
    printf -v child 'chain%02d' "$((index + 1))"
    printf '../rtl/%s.sv\n' "$unit" >> "$root/lists/hierarchy.f"
    if (( index < 31 )); then
        printf 'module %s(input wire incoming);\n  %s next_link(.incoming(incoming));\nendmodule\n' "$unit" "$child" > "$root/rtl/$unit.sv"
        continue
    fi
    {
        printf 'module %s(input wire incoming);\n' "$unit"
        printf '%s\n' '  `include "settings.svh"'
        for ((branch = 0; branch < fanout; branch++)); do
            printf -v leaf 'leaf%03d' "$branch"
            printf '  %s u_%s(.incoming(incoming));\n' "$leaf" "$leaf"
        done
        printf 'endmodule\n'
    } > "$root/rtl/$unit.sv"
done
for ((branch = 0; branch < fanout; branch++)); do
    printf -v leaf 'leaf%03d' "$branch"
    printf '../rtl/%s.sv\n' "$leaf" >> "$root/lists/hierarchy.f"
    {
        printf 'module %s(input wire incoming);\n' "$leaf"
        for ((signal = 0; signal < declarations; signal++)); do
            printf '  wire probe_%d = incoming;\n' "$signal"
        done
        printf 'endmodule\n'
    } > "$root/rtl/$leaf.sv"
done
printf '%s\n' 'module unimported_decoy; endmodule' > "$root/excluded/unimported_decoy.sv"
printf 'files=%d depth=32 fanout=%d declarations_per_leaf=%d signal=top.probe_net\n' \
    "$((fanout + 34))" "$fanout" "$declarations"
