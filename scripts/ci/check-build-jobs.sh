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

# Remaining cgroup memory is conservative: only inactive file pages that are
# not shared memory are credited. Active file pages and tmpfs/shmem are not
# reclaimable without swap, so they must not create headroom.
printf '10737418240\n' > cgroup/memory.max
printf '9663676416\n' > cgroup/memory.current
printf 'anon 1073741824\nfile 9663676416\ninactive_file 8589934592\nshmem 0\n' > cgroup/memory.stat
cache_expected=$((expected < 2 ? expected : 2))
[[ $(vedit_default_jobs 3072 proc cgroup) == "$cache_expected" ]]
# 7 of the 8 GiB inactive count is shmem/tmpfs: not reclaimable without swap.
printf 'inactive_file 8589934592\nshmem 7516192768\n' > cgroup/memory.stat
[[ $(vedit_default_jobs 3072 proc cgroup) == 1 ]]
# No inactive field at all means zero deduction; file/total_cache is not credited.
printf 'file 8589934592\n' > cgroup/memory.stat
[[ $(vedit_default_jobs 3072 proc cgroup) == 1 ]]
rm cgroup/memory.current
[[ $(vedit_default_jobs 3072 proc cgroup) == "$expected" ]]
printf 'max\n' > cgroup/memory.max
rm cgroup/memory.stat
[[ $(vedit_default_jobs 3072 proc cgroup) == "$expected" ]]
rm cgroup/parent/cpu.max
printf '3221225472\n' > cgroup/parent/memory.max
printf '2684354560\n' > cgroup/parent/memory.current
printf 'anon 2684354560\n' > cgroup/parent/memory.stat
[[ $(vedit_default_jobs 3072 proc cgroup) == 1 ]]

# Reviewer tmpfs reproducer: a 1.5 GiB swap-disabled cgroup with a 416 MiB
# tmpfs and a 64 MiB per-job budget. One job fits; 7 was the old overcommit.
mkdir -p proc-tmpfs/self cgroup-tmpfs/job
printf 'MemAvailable: 33554432 kB\n' > proc-tmpfs/meminfo
printf '0::/job\n' > proc-tmpfs/self/cgroup
printf '1610612736\n' > cgroup-tmpfs/job/memory.max
printf '800000 100000\n' > cgroup-tmpfs/job/cpu.max
printf '3244032\n' > cgroup-tmpfs/job/memory.current
printf 'anon 585728\nfile 2658304\ninactive_file 0\n' > cgroup-tmpfs/job/memory.stat
tmpfs_before=$(env -u OMP_NUM_THREADS -u OMP_THREAD_LIMIT nproc)
if ((tmpfs_before > 7)); then tmpfs_before=7; fi
[[ $(vedit_default_jobs 64 proc-tmpfs cgroup-tmpfs) == "$tmpfs_before" ]]
printf '440991744\n' > cgroup-tmpfs/job/memory.current
printf 'anon 585728\nfile 437620736\nshmem 436207616\nfile_dirty 4096\ninactive_file 1306624\n' > cgroup-tmpfs/job/memory.stat
[[ $(vedit_default_jobs 64 proc-tmpfs cgroup-tmpfs) == 1 ]]
printf 'Resource fixture: swap-disabled tmpfs (7 before the conservative fix)\n'

# Reviewer ancestor reproducer: a 10 GiB cap with 8 GiB current and 7 GiB
# unswappable shmem under the production 3 GiB/CMake-job budget. One job fits.
mkdir -p proc-head/self cgroup-head/parent/job
printf 'MemAvailable: 33554432 kB\n' > proc-head/meminfo
printf '0::/parent/job\n' > proc-head/self/cgroup
printf '800000 100000\n' > cgroup-head/parent/cpu.max
printf '10737418240\n' > cgroup-head/parent/memory.max
printf '8589934592\n' > cgroup-head/parent/memory.current
printf 'anon 1073741824\nfile 7516192768\nshmem 7516192768\ninactive_file 0\n' > cgroup-head/parent/memory.stat
[[ $(vedit_default_jobs 3072 proc-head cgroup-head) == 1 ]]
printf '629145600\n' > cgroup-head/parent/memory.current
printf 'anon 629145600\n' > cgroup-head/parent/memory.stat
head_low=$((expected < 2 ? expected : 2))
[[ $(vedit_default_jobs 3072 proc-head cgroup-head) == "$head_low" ]]
printf 'Resource fixture: ancestor cap with 7 GiB unswappable shmem (2 before the conservative fix)\n'

# v1 conservative credit: total_inactive_file minus total_shmem, zero deduction
# when no inactive field exists, sentinel ignored and a one-job clamp.
mkdir -p proc-v1/self cgroup-v1/memory/parent/job
printf 'MemAvailable: 33554432 kB\n' > proc-v1/meminfo
printf '4:memory:/parent/job\n' > proc-v1/self/cgroup
v1dir=cgroup-v1/memory/parent/job
v1_expected=$(env -u OMP_NUM_THREADS -u OMP_THREAD_LIMIT nproc)
if ((v1_expected > 10)); then v1_expected=10; fi
printf '10737418240\n' > "$v1dir/memory.limit_in_bytes"
printf '9663676416\n' > "$v1dir/memory.usage_in_bytes"
printf 'total_cache 9663676416\ntotal_inactive_file 8589934592\ntotal_shmem 0\n' > "$v1dir/memory.stat"
v1_cache_expected=$((v1_expected < 2 ? v1_expected : 2))
[[ $(vedit_default_jobs 3072 proc-v1 cgroup-v1) == "$v1_cache_expected" ]]
printf 'total_cache 9663676416\ntotal_inactive_file 8589934592\ntotal_shmem 7516192768\n' > "$v1dir/memory.stat"
[[ $(vedit_default_jobs 3072 proc-v1 cgroup-v1) == 1 ]]
printf 'total_cache 9663676416\n' > "$v1dir/memory.stat"
[[ $(vedit_default_jobs 3072 proc-v1 cgroup-v1) == 1 ]]
printf '9223372036854771712\n' > "$v1dir/memory.limit_in_bytes"
[[ $(vedit_default_jobs 3072 proc-v1 cgroup-v1) == "$v1_expected" ]]
printf '10737418240\n' > "$v1dir/memory.limit_in_bytes"
printf '16106127360\n' > "$v1dir/memory.usage_in_bytes"
rm "$v1dir/memory.stat"
[[ $(vedit_default_jobs 3072 proc-v1 cgroup-v1) == 1 ]]
printf 'Resource fixture: v1 conservative inactive memory, sentinel and clamp\n'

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
  if [[ ${VEDIT_FIXTURE_ALWAYS_FAIL:-0} == 1 ]]; then
    printf 'Permanent compiler failure\n' >&2
    exit 37
  fi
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

# Ninja: the shared policy must pass -j and replay once with -v on failure.
: > ninja-argv.log
ninja() {
  printf '%s\n' "$*" >> "$work/ninja-argv.log"
  [[ " $* " == *' -j 1 '* ]] && return 0
  return 41
}
status=0
VEDIT_QT6_BUILD_JOBS=3 vedit_ninja_build ninja -C fixture || status=$?
[[ "$status" == 41 ]]
grep -Fx -- '-j 3 -C fixture' ninja-argv.log
grep -Fx -- '-j 1 -v -C fixture' ninja-argv.log
unset -f ninja

# Real Ninja fixture (hosted runner and the build images have ninja).
if command -v ninja >/dev/null 2>&1; then
  mkdir -p ninja
  cat > ninja/compile.sh <<BASH
#!/usr/bin/env bash
set -euo pipefail
"$work/src/launcher" /bin/true
: > "\$1"
BASH
  chmod +x ninja/compile.sh
  ninja_jobs=$(vedit_build_jobs 1536 VEDIT_QT6_BUILD_JOBS)
  ninja_units=$((ninja_jobs + 2))
  if ((ninja_units > 16)); then ninja_units=16; fi
  ninja_configure() {
    local dir=$1 unit
    mkdir -p "ninja/$dir"
    {
      printf 'rule cc\n  command = %s $out\n  description = CC $out\n' "$work/ninja/compile.sh"
      for ((unit = 1; unit <= ninja_units; unit++)); do
        printf 'build out%s.o: cc\n' "$unit"
      done
      printf 'build all: phony'
      for ((unit = 1; unit <= ninja_units; unit++)); do
        printf ' out%s.o' "$unit"
      done
      printf '\ndefault all\n'
    } > "ninja/$dir/build.ninja"
  }

  ninja_configure default
  VEDIT_FIXTURE_RUN="$work/ninja/default" vedit_ninja_build ninja -C ninja/default 2>&1 |
    tee ninja/default.log
  selected=$(awk -F= '/^\[compile\] ninja jobs=/ { print $2 }' ninja/default.log)
  peak=$(awk '/^\+$/ { ++active; if (active > max) max=active } /^-$/ { --active } END { print max+0 }' \
    ninja/default/workers)
  ((peak <= selected && peak >= 1))
  if ((selected > 1)); then ((peak > 1)); fi
  [[ $(grep -cF 'Replaying once' ninja/default.log || true) == 0 ]]
  printf 'Real Ninja default: jobs=%s measured simultaneous compiler processes=%s\n' "$selected" "$peak"

  ninja_configure transient
  status=0
  VEDIT_FIXTURE_RUN="$work/ninja/transient" VEDIT_FIXTURE_FAIL_ONCE=1 VEDIT_QT6_BUILD_JOBS=2 \
    vedit_ninja_build ninja -C ninja/transient 2>&1 | tee ninja/transient.log || status=$?
  [[ "$status" != 0 ]]
  grep -Fx '[compile] ninja jobs=2' ninja/transient.log
  grep -F 'Injected one compiler failure' ninja/transient.log
  [[ $(grep -Fc 'Replaying once with jobs=1' ninja/transient.log) == 1 ]]
  grep -Fx "[compile] ninja diagnostic exit=0; returning original exit=$status" ninja/transient.log
  grep -F "$work/ninja/compile.sh" ninja/transient.log > /dev/null
  [[ -e ninja/transient/out1.o ]]

  ninja_configure permanent
  status=0
  VEDIT_FIXTURE_RUN="$work/ninja/permanent" VEDIT_FIXTURE_ALWAYS_FAIL=1 VEDIT_QT6_BUILD_JOBS=2 \
    vedit_ninja_build ninja -C ninja/permanent 2>&1 | tee ninja/permanent.log || status=$?
  [[ "$status" != 0 ]]
  [[ $(grep -Fc 'Replaying once with jobs=1' ninja/permanent.log) == 1 ]]
  grep -Fx "[compile] ninja diagnostic exit=$status; returning original exit=$status" ninja/permanent.log
  [[ ! -e ninja/permanent/out1.o ]]

  status=0
  VEDIT_QT6_BUILD_JOBS=0 vedit_ninja_build ninja -C ninja/default || status=$?
  [[ "$status" == 2 ]]
else
  printf 'SKIP: real Ninja fixture (ninja not installed; hosted runner and build images provide it)\n'
fi

# Docker callers: repository-root context, recipe path and forwarded overrides.
fakebin="$work/fakebin"
mkdir -p "$fakebin"
cat > "$fakebin/docker" <<'BASH'
#!/usr/bin/env bash
printf '%s\n' "$*" >> "${DOCKER_FAKE_LOG:?}"
exit 0
BASH
chmod +x "$fakebin/docker"

: > docker-argv.log
status=0
(
  cd "$ROOT"
  PATH="$fakebin:$PATH" DOCKER_FAKE_LOG="$work/docker-argv.log" \
    VEDIT_BUILD_JOBS=5 VEDIT_QT6_BUILD_JOBS=3 \
    bash -ec 'source scripts/lib.sh; load_versions; build_build_image "$1"' _ "$work/fake-image-build.log"
) || status=$?
[[ "$status" == 0 ]]
build_line=$(grep -E '^build ' docker-argv.log | tail -1)
[[ -n "$build_line" ]]
[[ "$build_line" == *"--build-arg VEDIT_BUILD_JOBS=5"* ]]
[[ "$build_line" == *"--build-arg VEDIT_QT6_BUILD_JOBS=3"* ]]
[[ "$build_line" == *"-f $ROOT/scripts/docker/Dockerfile.build"* ]]
[[ "$build_line" == *" $ROOT" ]]
[[ "$build_line" != *" $ROOT/scripts/docker" ]]
printf 'Docker Rust image call: forwarded overrides and root context\n'

: > docker-argv.log
status=0
(
  cd "$ROOT"
  PATH="$fakebin:$PATH" DOCKER_FAKE_LOG="$work/docker-argv.log" \
    bash -ec 'source scripts/lib-qt.sh; load_qt_versions; build_qt6_image "$1"' _ "$work/fake-qt-image.log"
) || status=$?
[[ "$status" == 0 ]]
qt_line=$(grep -E '^build ' docker-argv.log | tail -1)
[[ -n "$qt_line" ]]
[[ "$qt_line" == *"--target qt6-build"* ]]
[[ "$qt_line" == *"-f $ROOT/scripts/docker/Dockerfile.build"* ]]
[[ "$qt_line" == *" $ROOT" ]]
printf 'Docker Qt image call: root context and recipe path\n'

# The real context must contain exactly the files the Dockerfile copies.
if command -v docker >/dev/null 2>&1 && docker info >/dev/null 2>&1; then
  probe="$work/Dockerfile.context-probe"
  cat > "$probe" <<'PROBE'
FROM scratch
COPY scripts/lib-build-jobs.sh /helper
COPY scripts/docker/Dockerfile.build /recipe
COPY scripts/docker/vault.repo.in /vault.repo.in
PROBE
  mkdir -p "$ROOT/target/docker-config"
  DOCKER_CONFIG="${DOCKER_CONFIG:-$ROOT/target/docker-config}" \
    docker build --progress=plain -f "$probe" -t "vedit-build-context-probe:$$" "$ROOT" \
    > "$work/context-probe.log" 2>&1
  docker image inspect "vedit-build-context-probe:$$" > /dev/null
  docker rmi "vedit-build-context-probe:$$" > /dev/null
  printf 'Docker context probe PASS: allowlist provides helper, recipe and vault.repo.in\n'

  cat > "$work/Dockerfile.context-negative" <<'PROBE'
FROM scratch
COPY README.md /readme
PROBE
  if DOCKER_CONFIG="$ROOT/target/docker-config" \
    docker build --progress=plain -f "$work/Dockerfile.context-negative" \
    -t "vedit-build-context-negative:$$" "$ROOT" > "$work/context-negative.log" 2>&1; then
    printf 'FAIL: .dockerignore sent an excluded product file to the build context\n' >&2
    exit 1
  fi
  printf 'Docker context negative PASS: excluded product file is not in the context\n'
else
  printf 'SKIP: docker context probe (docker daemon unavailable)\n'
fi

printf 'Build jobs regression PASS\n'
