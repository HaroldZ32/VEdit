#!/usr/bin/env bash
# Check required docs and versioned references in current release instructions.
source "$(dirname "${BASH_SOURCE[0]}")/_common.sh"

required=(README.md docs/BUILD.md docs/USER_GUIDE.md THIRD_PARTY_NOTICES.md)
missing=()
for rel in "${required[@]}"; do
  [ -s "$ROOT/$rel" ] || missing+=("$rel")
done
if [ "${#missing[@]}" -gt 0 ]; then
  no_gate "[docs] FAIL: missing or empty required documents: ${missing[*]}"
fi

fail=0
for rel in "${required[@]}"; do
  # A doc that is one line long does not pass; require at least 10 non-empty lines.
  lines=$(grep -cve '^[[:space:]]*$' "$ROOT/$rel" || true)
  if [ "${lines:-0}" -lt 10 ]; then
    echo "[docs] FAIL: $rel has only ${lines:-0} non-empty lines"
    fail=1
  fi
done
[ "$fail" -eq 0 ] || exit 1

version=$(bash "$ROOT/scripts/ci-qt6.sh" version)
notes="docs/releases/$version.md"

check_versions() {
  local path=$1 heading=${2:-}
  awk -v expected="$version" -v path="$path" -v heading="$heading" -v notes="$notes" '
    BEGIN {
      semver = "[0-9]+[.][0-9]+[.][0-9]+(-[[:alnum:]]+([.-][[:alnum:]]+)*)?"
      active = (heading == "")
    }
    function check(prefix, suffix,   rest, token) {
      rest = $0
      while (match(rest, prefix semver suffix)) {
        token = substr(rest, RSTART, RLENGTH)
        rest = substr(rest, RSTART + RLENGTH)
        sub("^" prefix, "", token)
        sub(suffix "$", "", token)
        if (token != expected) {
          printf "[docs] FAIL: %s:%d references %s (expected %s)\n", path, FNR, token, expected
          failed = 1
        }
      }
    }
    /^```/ { fenced = !fenced }
    !fenced && heading != "" && match($0, /^#+ /) {
      if ($0 == heading) {
        level = RLENGTH
        found = active = 1
      } else if (active && RLENGTH <= level) {
        active = 0
      }
    }
    FNR == 1 && path == notes { check("^VEdit ", "") }
    active {
      check("VEdit-", "-x86_64[.](AppImage|run)")
      check("vedit-", "-linux-x86_64([.]tar[.]gz)?")
      check("vedit-app[[:blank:]]+", "")
      check("github[.]com/HaroldZ32/VEdit/releases/(tag|download)/v", "")
      check("docs/releases/", "[.]md")
      check("[*][*]版本号[*][*]为 [*][*]", "[*][*]")
    }
    END {
      if (heading != "" && !found) {
        printf "[docs] FAIL: %s is missing section %s\n", path, heading
        failed = 1
      }
      exit failed
    }
  ' "$ROOT/$path"
}

check_versions README.md '## 安装与运行' || fail=1
check_versions docs/USER_GUIDE.md '## 附录 A 产物形态与安装' || fail=1
check_versions docs/BUILD.md '### 7.1 Qt 交付物' || fail=1
check_versions packaging/runtime/verify/STEPS.md || fail=1
if [ -f "$ROOT/$notes" ]; then
  check_versions "$notes" '### 下载与启动' || fail=1
elif grep -Fq "$notes" "$ROOT/README.md"; then
  no_gate "[docs] FAIL: README.md links to missing $notes"
fi
[ "$fail" -eq 0 ] || exit 1
echo "[docs] PASS: ${required[*]}"
echo "[docs] PASS: current release references match $version"
