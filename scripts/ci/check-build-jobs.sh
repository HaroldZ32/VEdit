#!/usr/bin/env bash
# Compile a small project with the real build tool and exercise Cargo exit cases.
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
# shellcheck source=../lib-build-jobs.sh
source "$ROOT/scripts/lib-build-jobs.sh"

unset VEDIT_BUILD_JOBS VEDIT_QT6_BUILD_JOBS CMAKE_BUILD_PARALLEL_LEVEL CARGO_BUILD_JOBS
mkdir -p "$ROOT/target"
work=$(mktemp -d "$ROOT/target/compile-jobs.XXXXXX")
cd "$work"
printf 'Fixture logs: %s\n' "${work#"$ROOT/"}"

mkdir -p proc/self cgroup/parent/job
printf 'MemAvailable: 33554432 kB\n' > proc/meminfo
printf '0::/parent/job\n' > proc/self/cgroup
printf '250000 100000\n' > cgroup/parent/cpu.max
printf '5368709120\n' > cgroup/memory.max
[[ $(vedit_default_jobs 3072 proc cgroup) == 1 ]]
printf '10737418240\n' > cgroup/memory.max
expected=$(env -u OMP_NUM_THREADS -u OMP_THREAD_LIMIT nproc)
if ((expected > 2)); then expected=2; fi
[[ $(vedit_default_jobs 3072 proc cgroup) == "$expected" ]]
printf 'Resource fixture: memory-limited=1 cpu-quota-limited=%s\n' "$expected"
[[ $(VEDIT_BUILD_JOBS=7 vedit_build_jobs 3072 CMAKE_BUILD_PARALLEL_LEVEL) == 7 ]]
[[ $(VEDIT_BUILD_JOBS=7 CMAKE_BUILD_PARALLEL_LEVEL=3 vedit_build_jobs 3072 CMAKE_BUILD_PARALLEL_LEVEL) == 3 ]]
[[ $(CARGO_BUILD_JOBS=2 VEDIT_QT6_BUILD_JOBS=4 vedit_build_jobs 1536 CARGO_BUILD_JOBS VEDIT_QT6_BUILD_JOBS) == 2 ]]
status=0
VEDIT_BUILD_JOBS=0 vedit_build_jobs 3072 || status=$?
[[ "$status" == 2 ]]

mkdir src
cat > src/CMakeLists.txt <<'CMAKE'
cmake_minimum_required(VERSION 3.15)
project(build_jobs C)
file(GLOB inputs "part*.c")
add_library(parts STATIC ${inputs})
CMAKE
cat > src/launcher <<'BASH'
#!/usr/bin/env bash
set -euo pipefail
{
  flock 9
  if [[ ${VEDIT_FIXTURE_FAIL_ONCE:-0} == 1 && ! -f "$VEDIT_FIXTURE_RUN/failed" ]]; then
    : > "$VEDIT_FIXTURE_RUN/failed"
    printf 'Injected one compiler failure\n' >&2
    exit 37
  fi
  printf '+\n' >> "$VEDIT_FIXTURE_RUN/workers"
} 9> "$VEDIT_FIXTURE_RUN/lock"
sleep 0.2
status=0
"$@" || status=$?
(
  flock 9
  printf -- '-\n' >> "$VEDIT_FIXTURE_RUN/workers"
) 9> "$VEDIT_FIXTURE_RUN/lock"
exit "$status"
BASH
chmod +x src/launcher
jobs=$(vedit_build_jobs 3072 CMAKE_BUILD_PARALLEL_LEVEL)
# More translation units than workers, up to a small bound for a CI smoke test.
units=$((jobs + 2))
if ((units > 16)); then units=16; fi
for ((unit = 1; unit <= units; unit++)); do
  printf 'int part_%s(void) { return %s; }\n' "$unit" "$unit" > "src/part$unit.c"
done

configure() {
  mkdir "$1"
  cmake -S src -B "$1" -G 'Unix Makefiles' -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER_LAUNCHER="$work/src/launcher" > "$1/configure.log"
}

configure default
VEDIT_FIXTURE_RUN="$work/default" vedit_cmake_build cmake default 2>&1 | tee default/build.log
selected=$(awk -F= '/^\[compile\] cmake jobs=/ { print $2 }' default/build.log)
peak=$(awk '/^\+$/ { ++active; if (active > max) max=active } /^-$/ { --active } END { print max+0 }' default/workers)
((peak <= selected && peak >= 1))
if ((selected > 1)); then ((peak > 1)); fi
[[ $(grep -cF 'Replaying once' default/build.log || true) == 0 ]]
printf 'Real CMake default: jobs=%s measured simultaneous compiler processes=%s\n' "$selected" "$peak"

configure transient
status=0
VEDIT_FIXTURE_RUN="$work/transient" VEDIT_FIXTURE_FAIL_ONCE=1 CMAKE_BUILD_PARALLEL_LEVEL=2 \
  vedit_cmake_build cmake transient 2>&1 | tee transient/build.log || status=$?
[[ "$status" == 2 && -s transient/libparts.a ]]
grep -Fx '[compile] cmake jobs=2' transient/build.log
grep -F 'Injected one compiler failure' transient/build.log
[[ $(grep -Fc 'Replaying once with jobs=1' transient/build.log) == 1 ]]
grep -Fx '[compile] cmake diagnostic exit=0; returning original exit=2' transient/build.log
grep -E -- ' -O3 .* -c ' transient/build.log > /dev/null

printf '#error deliberate permanent compiler failure\n' > src/part1.c
configure permanent
status=0
VEDIT_FIXTURE_RUN="$work/permanent" VEDIT_BUILD_JOBS=2 \
  vedit_cmake_build cmake permanent 2>&1 | tee permanent/build.log || status=$?
[[ "$status" == 2 && ! -e permanent/libparts.a ]]
[[ $(grep -Fc 'Replaying once with jobs=1' permanent/build.log) == 1 ]]
grep -Fx '[compile] cmake diagnostic exit=2; returning original exit=2' permanent/build.log

# Record CLI flags and observe the compiler and runtime failures independently.
cargo() {
  printf '%s\n' "$*" >> "$work/cargo-argv.log"
  case " $* " in
    *' --no-run '*)
      if [[ " $* " == *' --verbose '* ]]; then return 0; fi
      return "${compile_status:-0}" ;;
    *) return "${test_status:-0}" ;;
  esac
}

status=0
compile_status=37 CARGO_BUILD_JOBS=5 vedit_cargo_test --workspace || status=$?
[[ "$status" == 37 ]]
[[ $(wc -l < cargo-argv.log) == 2 ]]
grep -Fx 'test --jobs 5 --no-run --workspace' cargo-argv.log
grep -Fx 'test --jobs 1 --verbose --no-run --workspace' cargo-argv.log

: > cargo-argv.log
status=0
test_status=38 CARGO_BUILD_JOBS=2 vedit_cargo_test --workspace || status=$?
[[ "$status" == 38 ]]
[[ $(wc -l < cargo-argv.log) == 2 ]]
grep -Fx 'test --jobs 2 --no-run --workspace' cargo-argv.log
grep -Fx 'test --jobs 2 --workspace' cargo-argv.log

make() {
  printf '%s\n' "$*" >> "$work/make-argv.log"
  if [[ $2 == 1 ]]; then return 0; fi
  return 39
}
status=0
VEDIT_BUILD_JOBS=3 vedit_make_build all || status=$?
[[ "$status" == 39 && $(wc -l < make-argv.log) == 2 ]]
grep -Fx -- '-j 3 all' make-argv.log
grep -Fx -- '-j 1 V=1 VERBOSE=1 all' make-argv.log
printf 'Build jobs regression PASS\n'
