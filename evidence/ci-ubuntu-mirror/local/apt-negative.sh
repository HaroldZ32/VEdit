#!/bin/sh
set -eu
export LC_ALL=C TZ=UTC
suite=resolute-updates
package=libc6=2.43-2ubuntu2.4
name=libc6_2.43-2ubuntu2.4_amd64.deb
fixture=/probe
route_root=/tmp/vedit-apt-negative
mkdir -p "$route_root" "$route_root/download"
chmod 755 "$route_root"
chown _apt:root "$route_root/download"
cd "$route_root/download"
apt-get --version | awk 'NR==1'
for route in azure archive nov1 nov2; do
    mkdir -p "$route_root/$route/dists/$suite/main/binary-amd64" "$route_root/$route/pool/main/g/glibc"
done
printf 'file:%s/azure/\tpriority:1 type:deb\nfile:%s/archive/\tpriority:2 type:deb\nfile:%s/nov1/\tpriority:3\nfile:%s/nov2/\tpriority:4 type:deb\n' \
    "$route_root" "$route_root" "$route_root" "$route_root" >/etc/apt/vedit-ubuntu-mirrors.txt
printf '%s\n' 'Types: deb' 'URIs: mirror+file:/etc/apt/vedit-ubuntu-mirrors.txt' \
    "Suites: $suite" 'Components: main' 'Check-Valid-Until: no' \
    'Signed-By: /usr/share/keyrings/ubuntu-archive-keyring.gpg' >/tmp/vedit-probe.sources
cp "$fixture/$suite.InRelease" "$route_root/nov1/dists/$suite/InRelease"
cp "$fixture/$suite.InRelease" "$route_root/azure/dists/$suite/InRelease"
cp "$fixture/$suite.main.amd64.Packages.xz" "$route_root/nov1/dists/$suite/main/binary-amd64/Packages.xz"
cp "$fixture/$suite.main.amd64.Packages.xz" "$route_root/azure/dists/$suite/main/binary-amd64/Packages.xz"
cp "$fixture/$name" "$route_root/nov2/pool/main/g/glibc/$name"
apt_probe() {
    local lists=$1
    shift
    mkdir -p "$lists/partial"
    apt-get -o Dir::Etc::SourceList=/tmp/vedit-probe.sources -o Dir::Etc::SourceParts=- \
        -o Dir::State::lists="$lists" -o Acquire::Retries=0 -o Acquire::Languages=none \
        -o Acquire::By-Hash=false -o APT::Update::Error-Mode=any \
        -o 'Acquire::CompressionTypes::Order::=xz' "$@"
}
apt_probe "$route_root/lists" update
apt_probe "$route_root/lists" download "$package"
printf '%s  %s\n' a613b457f3ff9c84ebd28af8a05afdec22605ad9aed87c71e3a6ae5170aeb9ca "$name" | sha256sum -c -
mkdir "$route_root/corrupt"
chown _apt:root "$route_root/corrupt"
cd "$route_root/corrupt"
# Corrupt only the disposable payload. Leave its signed size unchanged.
deb="$route_root/nov2/pool/main/g/glibc/$name"
printf '\000' | dd of="$deb" bs=1 seek=0 count=1 conv=notrunc status=none
test "$(wc -c < "$deb")" -eq "$(wc -c < "$fixture/$name")"
rc=0
apt_probe "$route_root/lists" download "$package" >/tmp/corrupt-package.log 2>&1 || rc=$?
awk '1' /tmp/corrupt-package.log
test "$rc" = 100
grep -q 'Hash Sum mismatch' /tmp/corrupt-package.log
test ! -e "$name"
printf 'same_size_corrupt_payload_exit=%s\n' "$rc"
# A valid live-mirror Release remains available during this negative control.
sed 's/^Origin: Ubuntu$/Origin: Ubuntx/' "$fixture/$suite.InRelease" > "$route_root/nov1/dists/$suite/InRelease"
rc=0
apt_probe "$route_root/tampered-lists" update >/tmp/bad-release.log 2>&1 || rc=$?
awk '1' /tmp/bad-release.log
test "$rc" = 100
grep -Eiq 'BADSIG|bad signature|verification failed|was not verified' /tmp/bad-release.log
if grep -q 'file:/tmp/vedit-apt-negative/azure' /tmp/bad-release.log; then exit 1; fi
printf 'tampered_snapshot_release_exit=%s\n' "$rc"
printf 'APT_TRUST_CONTROLS_PASS\n'
