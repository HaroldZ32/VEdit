# Plugin activation and Linux child runtime

## Historical host regression

The focused CTest suite ran on Qt 6.10.2 and KF6 6.24.0. Both `vedit-plugin-host-tests` and `vedit-plugin-native-panel-tests` passed. The host test ran with `VEDIT_PLUGIN_EXEC` pointing to the launcher in a local runtime layout, so its process tests exercised that entry point. [CTest log](host-regressions.log)

The versioned graph fixture installs `alpha` depending on `beta`, two resource modules and rejection controls. It observes `beta` activating before `alpha`, delivers only the active direct dependent's profile, and rejects a wrong runtime and a missing dependency. A second startup makes native `beta` fail and observes rejection of its dependents even with a legacy `beta` in a later root. Existing cases also exercised legacy startup fallback, ABI and escaping-library rejection, real editor events, and stopping native processes and their descendants.

```sh
cmake --build <qt-build> --target vedit-plugin-exec-bin vedit-plugin-host-tests vedit-plugin-native-panel-tests
VEDIT_PLUGIN_EXEC=<runtime>/bin/vedit-plugin-exec \
  ctest --test-dir <qt-build> -R '^vedit-plugin-(host|native-panel)-tests$' -V
```

## Historical CentOS 7 process mappings

The test used CentOS 7 userspace with network disabled, a read-only root filesystem and read-only runtime, JDK and fixture mounts. The GLIBC_2.34 probe fails when invoked directly under glibc 2.17. It maps the AppDir loader and glibc 2.43 when invoked through `vedit-plugin-exec`. Its private `$ORIGIN` library resolves from a directory with a space in its name for both the dynamic parent and its separately executed dynamic child. A shebang entry maps host glibc 2.17, then its explicit helper invocation maps private glibc in the descendant. A separate static executable runs through the direct path. The pinned OpenJDK 21.0.13 JVM maps `libjvm.so` from the JDK mount and the loader and libc from the AppDir. It creates a new dynamic process via `ProcessBuilder` and the helper, with the same private mappings. [Candidate process mappings](candidate-centos7-mappings.log) [Previous AppDir comparison](centos7-mappings.log)

The candidate check extracts only the runtime files it exercises from the AppImage. It records the image and pinned firtool SHA-256. The actual CIRCT firtool 1.160.0 is statically linked and runs on the direct path. Its blocked-stdin `/proc` maps show the firtool ELF with no shared loader or libc. The probe covers CentOS 7 userspace on Linux `7.0.0-43-generic`. The actual kernel and CPU must support the instructions and syscalls required by each payload.

## Reproduce the generic runtime checks

Build the C probes with a modern x86-64 Linux toolchain. Then run `check-mappings.sh` inside CentOS 7 with absolute paths for the launcher, the probe directory and the AppDir. Use a container with a writable `/tmp` for the scratch files.

```sh
source_dir="$PWD/evidence/plugin-runtime"
probe_dir=/absolute/path/to/probes
mkdir -p "$probe_dir/relative tool"
cc -DLOCAL_LIBRARY -fPIC -shared "$source_dir/mapping-probe.c" \
  -o "$probe_dir/relative tool/libmapping-probe.so"
cc -Wall -Wextra -Werror "$source_dir/mapping-probe.c" \
  -L"$probe_dir/relative tool" -Wl,-rpath,'$ORIGIN' -lmapping-probe \
  -o "$probe_dir/relative tool/probe"
printf '#include <stdio.h>\nint main(void) { return puts("static probe OK") < 0; }\n' \
  | cc -x c -static - -o "$probe_dir/static-probe"
install -m0755 "$source_dir/check-mappings.sh" "$probe_dir/check-mappings.sh"
```

Inside the container, pass the paths as mounted there.

```sh
sh /probes/check-mappings.sh /app/bin/vedit-plugin-exec /probes /app
```
