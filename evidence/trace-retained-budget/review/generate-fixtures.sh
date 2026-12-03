#!/usr/bin/env bash
set -euo pipefail

# Run at the checkout root. A separate directory keeps the fixtures isolated.
fixture_root=$PWD/target/trace-review-fixtures
mkdir -p "$fixture_root"/{baseline-small,baseline-large,same-file-large,same-module-large,same-module-wires}

write_design() {
  local path=$1
  local include_noise=$2
  {
    printf '%s\n' 'module top(input logic d, output logic q);' \
      '  wire signal;' '  assign signal = d;' '  assign q = signal;'
    if test "$include_noise" -eq 1; then
      printf '%s\n' '`include "noise.svh"'
    fi
    printf '%s\n' endmodule
  } > "$path"
}

write_noise() {
  local path=$1
  local blocks=$2
  local assignments=$3
  local separate_module=$4
  awk -v blocks="$blocks" -v assignments="$assignments" -v wrapper="$separate_module" '
    BEGIN {
      if (wrapper) print "module unrelated;"
      for (block = 0; block < blocks; ++block) {
        printf "  initial begin : noise_%d\n    integer local_value;\n", block
        for (statement = 0; statement < assignments; ++statement) {
          print "    local_value = 1;"
        }
        print "  end"
      }
      if (wrapper) print "endmodule"
    }
  ' > "$path"
}

for variant in baseline-small baseline-large; do
  path=$fixture_root/$variant
  write_design "$path/design.sv" 0
  printf 'design.sv\nnoise.sv\n' > "$path/sources.f"
  printf '[project]\nfilelists = ["sources.f"]\n' > "$path/vedit.toml"
done
write_noise "$fixture_root/baseline-small/noise.sv" 1 1 1
write_noise "$fixture_root/baseline-large/noise.sv" 34 6000 1

path=$fixture_root/same-file-large
write_design "$path/design.sv" 0
printf '\n' >> "$path/design.sv"
tee -a "$path/design.sv" < "$fixture_root/baseline-large/noise.sv" > /dev/null
printf 'design.sv\n' > "$path/sources.f"

path=$fixture_root/same-module-large
write_design "$path/design.sv" 1
write_noise "$path/noise.svh" 70 6000 0
printf 'design.sv\n' > "$path/sources.f"

path=$fixture_root/same-module-wires
write_design "$path/design.sv" 1
awk 'BEGIN { for (wire = 0; wire < 250000; ++wire) printf "  wire unused_%d;\n", wire }' > "$path/noise.svh"
printf 'design.sv\n' > "$path/sources.f"
