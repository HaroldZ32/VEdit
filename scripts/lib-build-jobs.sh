#!/usr/bin/env bash
# shellcheck shell=bash
# Shared compile job limits. This file also runs in the CentOS 7 builders.

vedit_default_jobs() {
  local mib_per_job=$1
  local proc=${2:-/proc} cgroups=${3:-/sys/fs/cgroup}
  local cpus memory_kib controllers group dir quota period mount cpu_limit
  local limit usage inactive shmem deduction remaining
  cpus=$(env -u OMP_NUM_THREADS -u OMP_THREAD_LIMIT nproc 2>/dev/null ||
    getconf _NPROCESSORS_ONLN 2>/dev/null || printf '1\n')
  [[ "$cpus" =~ ^[1-9][0-9]*$ ]] || cpus=1
  memory_kib=$(awk '$1 == "MemAvailable:" { print $2; exit }' "$proc/meminfo" 2>/dev/null) || memory_kib=
  [[ "$memory_kib" =~ ^[1-9][0-9]*$ ]] || memory_kib=0

  # Walk the current cgroup and its ancestors. Docker may expose the current
  # cgroup as the mount root, even when /proc describes a longer path.
  while IFS=: read -r _ controllers group; do
    case ",$controllers," in
      ,,) dir=$cgroups ;;
      *,cpu,*)
        dir=$cgroups/cpu
        if [[ ! -d "$dir" ]]; then dir=$cgroups/cpu,cpuacct; fi ;;
      *,memory,*) dir=$cgroups/memory ;;
      *) continue ;;
    esac
    mount=$dir
    if [[ "$group/" != *'/../'* ]]; then dir+=${group%/}; fi
    while :; do
      quota= period= bytes=
      if [[ -r "$dir/cpu.max" ]]; then
        read -r quota period < "$dir/cpu.max" || true
      elif [[ -r "$dir/cpu.cfs_quota_us" && -r "$dir/cpu.cfs_period_us" ]]; then
        read -r quota < "$dir/cpu.cfs_quota_us" || true
        read -r period < "$dir/cpu.cfs_period_us" || true
      fi
      if [[ "$quota" =~ ^[1-9][0-9]*$ && "$period" =~ ^[1-9][0-9]*$ ]]; then
        cpu_limit=$((quota / period))
        if ((cpu_limit < cpus)); then cpus=$cpu_limit; fi
      fi
      # Memory: v2 (memory.max / memory.current) or v1 (memory.limit_in_bytes /
      # memory.usage_in_bytes). Both mount roots and ancestors are walked, so a
      # parent limit or a parent's current usage bounds the child as well.
      # Only INACTIVE file pages that are not shared memory are credited as
      # reclaimable: active file pages are not, and tmpfs/shmem pages cannot be
      # reclaimed without swap, so the shmem count is subtracted from the
      # inactive-file count (clamped at zero). If the kernel exposes no inactive
      # field the credit is zero. A v2 "max" or the v1 unlimited sentinel means
      # the limit is ignored; without a readable usage file only the limit is
      # used, and with no cgroup file at all /proc/meminfo remains the fallback.
      limit= usage= inactive= shmem= deduction= remaining=
      if [[ -r "$dir/memory.max" ]]; then
        read -r limit < "$dir/memory.max" || limit=
        [[ "$limit" == "max" ]] && limit=
      elif [[ -r "$dir/memory.limit_in_bytes" ]]; then
        read -r limit < "$dir/memory.limit_in_bytes" || limit=
        if [[ "$limit" =~ ^[0-9]+$ ]] && ((limit >= 1125899906842624)); then
          limit=
        fi
      fi
      if [[ "$limit" =~ ^[0-9]+$ ]]; then
        if [[ -r "$dir/memory.current" ]]; then
          read -r usage < "$dir/memory.current" || usage=
        elif [[ -r "$dir/memory.usage_in_bytes" ]]; then
          read -r usage < "$dir/memory.usage_in_bytes" || usage=
        fi
        if [[ -r "$dir/memory.stat" ]]; then
          read -r inactive shmem < <(awk '
            $1 == "inactive_file" || $1 == "total_inactive_file" { inactive = $2 }
            $1 == "shmem" || $1 == "total_shmem" { shmem = $2 }
            END { print (inactive == "" ? 0 : inactive), (shmem == "" ? 0 : shmem) }
          ' "$dir/memory.stat" 2>/dev/null) || true
          [[ "$inactive" =~ ^[0-9]+$ ]] || inactive=0
          [[ "$shmem" =~ ^[0-9]+$ ]] || shmem=0
          if ((inactive > shmem)); then deduction=$((inactive - shmem)); fi
        fi
        [[ "$usage" =~ ^[0-9]+$ ]] || usage=0
        if ((deduction > 0)); then
          if ((deduction >= usage)); then usage=0; else usage=$((usage - deduction)); fi
        fi
        ((usage < limit)) || usage=$limit
        remaining=$(((limit - usage) / 1024))
        if ((remaining < memory_kib)); then memory_kib=$remaining; fi
      fi
      [[ "$dir" != "$mount" ]] || break
      dir=${dir%/*}
    done
  done < "$proc/self/cgroup"

  local memory_jobs=$(((memory_kib / 1024 - 1024) / mib_per_job))
  if ((memory_jobs < cpus)); then cpus=$memory_jobs; fi
  if ((cpus < 1)); then cpus=1; fi
  printf '%s\n' "$cpus"
}

vedit_build_jobs() {
  local mib_per_job=$1 name
  shift
  for name in "$@" VEDIT_BUILD_JOBS; do
    local value=${!name-}
    [[ -n "$value" ]] || continue
    if [[ ! "$value" =~ ^[1-9][0-9]{0,8}$ ]]; then
      printf '[compile] %s must be a positive job count (got %s)\n' "$name" "$value" >&2
      return 2
    fi
    printf '%s\n' "$value"
    return 0
  done
  vedit_default_jobs "$mib_per_job"
}

vedit_compile_retry() {
  local jobs=$1 runner=$2 tool=$3 status replay=0
  shift 3
  printf '[compile] %s jobs=%s\n' "$tool" "$jobs" >&2
  if "$runner" "$jobs" 0 "$tool" "$@"; then
    return 0
  else
    status=$?
  fi
  printf '[compile] %s exited %s. Replaying once with jobs=1 and verbose output.\n' "$tool" "$status" >&2
  "$runner" 1 1 "$tool" "$@" || replay=$?
  printf '[compile] %s diagnostic exit=%s; returning original exit=%s\n' "$tool" "$replay" "$status" >&2
  return "$status"
}

vedit_run_cmake() {
  local jobs=$1 verbose=$2 cmake_bin=$3 build_dir=$4
  shift 4
  local args=(--build "$build_dir" --parallel "$jobs")
  if ((verbose)); then args+=(--verbose); fi
  "$cmake_bin" "${args[@]}" "$@"
}

vedit_cmake_build() {
  local jobs
  jobs=$(vedit_build_jobs 3072 VEDIT_QT6_BUILD_JOBS CMAKE_BUILD_PARALLEL_LEVEL) || return
  vedit_compile_retry "$jobs" vedit_run_cmake "$@"
}

vedit_run_cargo() {
  local jobs=$1 verbose=$2 tool=$3 subcommand=$4
  shift 4
  local args=(--jobs "$jobs")
  if ((verbose)); then args+=(--verbose); fi
  "$tool" "$subcommand" "${args[@]}" "$@"
}

vedit_cargo_compile() {
  local jobs
  jobs=$(vedit_build_jobs 1536 CARGO_BUILD_JOBS VEDIT_QT6_BUILD_JOBS) || return
  vedit_compile_retry "$jobs" vedit_run_cargo cargo "$@"
}

vedit_cargo_test() {
  local jobs
  jobs=$(vedit_build_jobs 1536 CARGO_BUILD_JOBS VEDIT_QT6_BUILD_JOBS) || return
  vedit_compile_retry "$jobs" vedit_run_cargo cargo test --no-run "$@" || return
  vedit_run_cargo "$jobs" 0 cargo test "$@"
}

vedit_run_make() {
  local jobs=$1 verbose=$2 tool=$3
  shift 3
  local args=(-j "$jobs")
  if ((verbose)); then args+=(V=1 VERBOSE=1); fi
  "$tool" "${args[@]}" "$@"
}

vedit_make_build() {
  local jobs
  jobs=$(vedit_build_jobs 1536 VEDIT_QT6_BUILD_JOBS) || return
  vedit_compile_retry "$jobs" vedit_run_make make "$@"
}

vedit_run_ninja() {
  local jobs=$1 verbose=$2 ninja_bin=$3
  shift 3
  local args=(-j "$jobs")
  if ((verbose)); then args+=(-v); fi
  "$ninja_bin" "${args[@]}" "$@"
}

vedit_ninja_build() {
  local jobs
  jobs=$(vedit_build_jobs 1536 VEDIT_QT6_BUILD_JOBS) || return
  vedit_compile_retry "$jobs" vedit_run_ninja "$@"
}
