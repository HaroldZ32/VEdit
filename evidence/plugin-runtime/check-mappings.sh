#!/bin/sh
set -eu

helper=$1
work=$2
jdk=$3
runtime=$4
program="$work/relative tool/probe"

printf 'HOST %s; kernel %s\n' "$(getconf GNU_LIBC_VERSION)" "$(uname -r)"
if "$program" direct > /tmp/runtime-direct.log 2>&1; then
    printf '%s\n' 'The modern probe unexpectedly ran on the host glibc.' >&2
    exit 1
fi
grep -F GLIBC_2.34 /tmp/runtime-direct.log

assert_maps() {
    name=$1
    rows=$2
    grep -F "MAPS $name " "$rows"
    grep -m 1 -F "$runtime/ld-linux-x86-64.so.2" "$rows"
    grep -m 1 -F "$runtime/lib/libc.so.6" "$rows"
    if grep -E '/usr/lib64/(libc|ld)-|/lib64/(libc|ld)-' "$rows"; then
        printf '%s\n' 'Host libc or loader mapped in a runtime process.' >&2
        exit 1
    fi
}

"$helper" -- "$program" parent "$program" > /tmp/runtime-native.log
awk '/^MAPS parent / {show=1} /^MAPS native-grandchild / {show=0} show' /tmp/runtime-native.log > /tmp/runtime-parent.log
awk '/^MAPS native-grandchild / {show=1} show' /tmp/runtime-native.log > /tmp/runtime-child.log
assert_maps parent /tmp/runtime-parent.log
assert_maps native-grandchild /tmp/runtime-child.log
for rows in /tmp/runtime-parent.log /tmp/runtime-child.log; do
    grep -m 1 -F "$work/relative tool/libmapping-probe.so" "$rows"
done

cat > /tmp/runtime-wrapper <<'SCRIPT'
#!/bin/sh
set -eu
test -z "${LD_LIBRARY_PATH+x}"
grep -E '/(usr/)?lib64/libc-2\.17\.so' "/proc/$$/maps" | awk 'NR == 1'
exec "$VEDIT_PLUGIN_EXEC" -- "$1" script-grandchild
SCRIPT
chmod 0755 /tmp/runtime-wrapper
LD_LIBRARY_PATH=/outside-runtime "$helper" -- /tmp/runtime-wrapper "$program" > /tmp/runtime-script.log
grep -E '/(usr/)?lib64/libc-2\.17\.so' /tmp/runtime-script.log
awk '/^MAPS script-grandchild / {show=1} show' /tmp/runtime-script.log > /tmp/runtime-script-child.log
assert_maps script-grandchild /tmp/runtime-script-child.log

"$helper" -- "$work/static-probe" | grep -F 'static probe OK'
"$helper" -- "$jdk/bin/java" -Djdk.lang.Process.launchMechanism=FORK \
    -cp "$work" RuntimeProbe "$program" > /tmp/runtime-java.log
awk '/^MAPS java / {show=1} /^MAPS java-grandchild / {show=0} show' /tmp/runtime-java.log > /tmp/runtime-jvm.log
awk '/^MAPS java-grandchild / {show=1} show' /tmp/runtime-java.log > /tmp/runtime-java-child.log
assert_maps java /tmp/runtime-jvm.log
grep -m 1 -F "$jdk/lib/server/libjvm.so" /tmp/runtime-jvm.log
assert_maps java-grandchild /tmp/runtime-java-child.log

if [ "$#" -ge 5 ]; then
    firtool=$5
    "$helper" -- "$firtool" --version
    mkfifo /tmp/runtime-firtool-input
    exec 3<> /tmp/runtime-firtool-input
    "$helper" -- "$firtool" - <&3 >/tmp/runtime-firtool.log 2>&1 &
    child=$!
    trap 'kill "$child" 2>/dev/null || true' EXIT
    for attempt in 1 2 3 4 5; do
        if grep -F "$firtool" "/proc/$child/maps" > /tmp/runtime-firtool.maps; then
            break
        fi
        sleep 1
    done
    grep -m 1 -F "$firtool" /tmp/runtime-firtool.maps
    if grep -E '/(ld-linux|ld-[0-9]|libc[.-])' "/proc/$child/maps"; then
        printf '%s\n' 'The static firtool unexpectedly mapped a loader or shared libc.' >&2
        exit 1
    fi
    printf '%s\n' 'firtool ran as a static executable without a mapped loader or shared libc.'
    kill "$child"
    wait "$child" 2>/dev/null || true
    trap - EXIT
fi

if "$helper" -- relative 2>/tmp/runtime-invalid.log; then exit 1; fi
grep -F 'expected an absolute executable path' /tmp/runtime-invalid.log
printf '%s\n' 'Runtime mapping checks passed.'
