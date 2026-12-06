#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C.UTF-8 TZ=UTC SOURCE_DATE_EPOCH=1792439739

inputs=/vedit-source/build/slang-server
if ! cmp /opt/vedit/qt6-build.recipe /vedit-source/scripts/docker/Dockerfile.build; then
    echo 'ERROR: the slang-server builder image does not match the Qt6 build recipe. Rebuild the Qt6 builder image.' >&2
    exit 1
fi
cd /vedit-output
checkout=$PWD/source
mkdir -p "$checkout" dependencies
while read -r name repository commit sha256; do
    case "$name" in ''|'#') continue ;; esac
    archive="$PWD/cache/$name-$commit.tar.gz"
    printf '%s  %s\n' "$sha256" "$archive" | sha256sum --check --strict
    case "$name" in
        slang-server) destination=$checkout ;;
        slang|reflect-cpp|ctre) destination=$checkout/external/$name ;;
        *) destination=$PWD/dependencies/$name ;;
    esac
    mkdir -p "$destination"
    tar -xzf "$archive" --strip-components=1 -C "$destination"
done < "$inputs/sources.lock"

server_commit=$(awk '$1 == "slang-server" {print $3}' "$inputs/sources.lock")
for correction in "$inputs"/patches/*.patch; do
    patch --directory="$checkout" --strip=1 --batch --forward --fuzz=0 < "$correction"
done
patch_hash=$(sha256sum "$inputs"/patches/*.patch | sha256sum | cut -c1-12)
cmake -S "$checkout" -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG' \
    -DCMAKE_DISABLE_FIND_PACKAGE_Git=TRUE \
    "-DSLANG_SERVER_VERSION_HASH=${server_commit:0:7}-vedit.$patch_hash" \
    -DSLANG_SERVER_INCLUDE_TESTS=OFF -DSLANG_SERVER_INCLUDE_INSTALL=OFF \
    -DSLANG_SERVER_STATIC_LINK_STDLIB=ON -DBUILD_SHARED_LIBS=OFF \
    -DSLANG_USE_MIMALLOC=OFF -DFETCHCONTENT_FULLY_DISCONNECTED=ON \
    "-DFETCHCONTENT_SOURCE_DIR_FMT=$PWD/dependencies/fmt" \
    "-DFETCHCONTENT_SOURCE_DIR_BOOST_REGEX=$PWD/dependencies/boost-regex" \
    "-DFETCHCONTENT_SOURCE_DIR_TOMLPLUSPLUS=$PWD/dependencies/tomlplusplus"
# shellcheck source=../../scripts/lib-build-jobs.sh
source /vedit-source/scripts/lib-build-jobs.sh
VEDIT_QT6_BUILD_JOBS="${VEDIT_SLANG_SERVER_JOBS:-${VEDIT_QT6_BUILD_JOBS:-}}" \
    vedit_cmake_build cmake build --target slang_server

mkdir -p artifact/licenses
install -m 0755 build/bin/slang-server artifact/slang-server
strip --strip-all artifact/slang-server
artifact/slang-server --version | grep -F "${server_commit:0:7}-vedit.$patch_hash"
readelf -d artifact/slang-server | grep NEEDED
if readelf -d artifact/slang-server | grep -E 'NEEDED.*(libstdc\+\+|libgcc_s)'; then
    echo 'ERROR: slang-server has a dynamic compiler-runtime dependency' >&2
    exit 1
fi
install -m 0644 "$checkout/LICENSE" artifact/licenses/slang-server-MIT.txt
install -m 0644 "$checkout/external/slang/LICENSE" artifact/licenses/slang-server-slang-MIT.txt
for component in reflect-cpp ctre; do
    install -m 0644 "$checkout/external/$component/LICENSE" "artifact/licenses/slang-server-$component.txt"
done
for component in fmt tomlplusplus; do
    install -m 0644 "dependencies/$component/LICENSE" "artifact/licenses/slang-server-$component.txt"
done
install -m 0644 "$inputs/boost-license.txt" artifact/licenses/slang-server-boost.txt
cd artifact
sha256sum slang-server licenses/*.txt > artifact.sha256
