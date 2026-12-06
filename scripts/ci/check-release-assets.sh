#!/usr/bin/env bash
set -euo pipefail

root=$(cd -P -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
ci=(bash "$root/scripts/ci-qt6.sh")
version=$("${ci[@]}" version)
packages=(
  "VEdit-$version-x86_64.AppImage"
  "VEdit-$version-x86_64.run"
  "vedit-$version-linux-x86_64.tar.gz"
  "vedit-plugin-sdk-$version-linux-x86_64.tar.gz"
  "vedit-plugin-template-$version-linux-x86_64.tar.gz"
)

scratch=$(realpath -e -- "${TMPDIR:-/tmp}")
work=$(mktemp -d -- "$scratch/vedit-release-assets.XXXXXXXX")
trap 'if [[ $work == "$scratch/"vedit-release-assets.* && $(realpath -e -- "$work") == "$work" ]]; then rm -rf -- "${work:?}"; fi' EXIT

mkdir "$work/exact"
(
  cd "$work/exact"
  for package in "${packages[@]}"; do
    printf 'fixture for %s\n' "$package" > "$package"
  done
  sha256sum -- "${packages[@]}" > SHA256SUMS
)
"${ci[@]}" release-assets "$work/exact" > "$work/exact.tsv"
printf '%s\n' "${packages[@]}" SHA256SUMS | diff -u - <(cut -f1 "$work/exact.tsv")
printf '%s\n' 'PASS exact five packages and SHA256SUMS'

reject() {
  local scenario=$1 diagnostic=$2
  if "${ci[@]}" release-assets "$work/$scenario" > "$work/$scenario.tsv" 2> "$work/$scenario.err"; then
    printf 'Unexpectedly accepted the %s release fixture\n' "$scenario" >&2
    exit 1
  fi
  test ! -s "$work/$scenario.tsv"
  grep -Fq -- "$diagnostic" "$work/$scenario.err"
  printf 'PASS rejected %s release fixture\n' "$scenario"
}

mkdir "$work/wrong-name"
(
  cd "$work/wrong-name"
  wrong=unexpected.tar.gz
  cp -- "$work/exact/${packages[0]}" "$wrong"
  for package in "${packages[@]:1}"; do cp -- "$work/exact/$package" .; done
  sha256sum -- "$wrong" "${packages[@]:1}" > SHA256SUMS
)
reject wrong-name 'Missing, empty or non-regular release asset'

cp -a -- "$work/exact" "$work/extra-asset"
(
  cd "$work/extra-asset"
  printf 'extra asset\n' > unexpected.vepk
  sha256sum -- unexpected.vepk >> SHA256SUMS
)
reject extra-asset 'Expected exactly 5 packages and SHA256SUMS'

cp -a -- "$work/exact" "$work/extra-checksum"
(
  cd "$work/extra-checksum"
  sha256sum -- "${packages[0]}" >> SHA256SUMS
)
reject extra-checksum '+++ SHA256SUMS'

cp -a -- "$work/exact" "$work/wrong-hash"
printf '%s\n' 'tampered asset' >> "$work/wrong-hash/${packages[0]}"
reject wrong-hash '+++ SHA256SUMS'
