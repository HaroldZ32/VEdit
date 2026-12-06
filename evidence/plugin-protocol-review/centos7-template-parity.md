# Default Hello Panel on clean CentOS 7

**The default plugin did not initialize on minimal CentOS 7.** The released editor and package operations started successfully. The template entrypoint requires `python3` on the plugin’s inherited `PATH`, and the clean system provides only Python 2.7.5. The release ships a compatible interpreter, which initialized the unchanged plugin when the control made it available through `PATH`.

| Tested input | SHA-256 |
| --- | --- |
| `VEdit-0.6.3-x86_64.AppImage` | `a5338d7b6f2f6546b30fea6b3278b48a3859c57d801227d0738dee7986073286` |
| `vedit-plugin-template-0.6.3-linux-x86_64.tar.gz` | `4991bf6300ff20e8d34f6c0ef247e6dbf09053b897119b03640170eb7aaabf3c` |
| `hello-panel.vepk` from the shipped `build.sh pack` | `bf7c616a436d784076d36cc239e051fbd694aed2defc6328f2dbb996aa8e3849` |
| Cached CentOS 7 Docker image | `be65f488b7764ad3638f236b7b515b3678369a5124c47b8d32916d6487418ea4` |

The editor ran through the extracted AppImage’s `AppRun` with the AppDir mounted read-only, `--network none`, a fresh user profile and `QT_QPA_PLATFORM=offscreen`. `AppRun --vepk validate` and `AppRun --vepk install` both returned 0. The template entrypoint began with `#!/usr/bin/env python3`.

```text
glibc: glibc 2.17
Host python: Python 2.7.5
Host python3: absent
STARTUP-TRACE ... launch-ready
PLUGIN stopped id=hello-panel reason=endpoint exited
PLUGIN stderr id=hello-panel ... /usr/bin/env: python3: No such file or directory
```

The control used a second fresh profile and the same AppImage and `.vepk`. Its only interpreter change was a temporary `python3` shim on the inherited `PATH` whose body ran `exec /review/squashfs-root/bin/python3 "$@"`. That shipped wrapper selects the private loader and `usr/lib/vhdl/python/bin/python3.12`. It returned the version below and let the actual packaged editor initialize Hello Panel.

```text
Shipped Python: Python 3.12.8
System Python 3 before control: absent
STARTUP-TRACE ... launch-ready
PLUGIN loaded id=hello-panel kind=protocol
```

Both editor invocations reached their eight-second observation timeout after reporting startup. For packaged launches, route the starter to the existing `AppDir/bin/python3` wrapper. A native development launch can keep using a compatible system Python. The same manifest entrypoint and JSON-RPC interface apply in both environments.
