# VEdit native plugin ABI v1

VEdit loads trusted native plugins into the editor process. A plugin can register commands and an interactive dock, receive editor events, and run an asynchronous process whose output appears in the editor. Install only libraries you trust to run with your user privileges.

## Layout and discovery

Each install root contains an immediate subdirectory for each plugin. Its name matches the plugin ID in both the manifest and the library descriptor.

```text
<install-root>/
  rust-panel/
    plugin.json
    libvedit_rust_panel.so
    assets/                 # Optional plugin-private resources
```

The editor still accepts the legacy unpacked native manifest with four fields. New `.vepk` packages use a schema 2 manifest.

```json
{
  "id": "rust-panel",
  "name": "Rust Panel Example",
  "abi": 1,
  "library": "libvedit_rust_panel.so"
}
```

`id` matches `[a-z0-9][a-z0-9_-]*`. `name` is the display name. `abi` is an integer. `library` is a relative path that resolves within the plugin directory. The editor scans the colon-separated roots in `VEDIT_PLUGIN_PATH` in order, then the user plugin directory. It uses the first absolute base among `VEDIT_HOST_XDG_DATA_HOME`, `XDG_DATA_HOME`, and `~/.local/share`, with `/vedit/plugins` appended.

Schema 2 requires `version`, `target: "linux-x86_64"`, `runtime: "vedit-linux-x86_64-v1"` and a `dependencies` array of `{ "id": "name", "version": "1.0.0" }` entries. An empty array declares no dependencies. The first valid candidate for each ID determines the version and dependency graph. A native plugin starts after its dependencies activate. The editor reports missing or incompatible dependencies, dependency cycles, and native startup failures and disables affected dependents. For legacy IDs the editor falls through to later legacy candidates if the first fails to start. Legacy manifests have no package version for exact dependency matching. Close and restart VEdit when installing, replacing or removing a package. See [standalone plugin development](PLUGIN_DEVELOPMENT.md) for the downloadable SDK and template.

## Library entry point and ownership

C and C++ authors include [plugin_v1.h](../include/vedit/plugin_v1.h) and export `vedit_plugin_query_v1`. The host checks manifest `abi` before loading/querying v1, then validates the descriptor before invoking `start`. Return a descriptor with static lifetime, `abi_version = VEDIT_PLUGIN_ABI_V1`, `struct_size = sizeof(VeditPluginV1)`, the matching ID, and all three callbacks. A v1 consumer checks the version and the minimum size of the fields it reads. For the host table, `VEDIT_HOST_V1_CORE_SIZE` covers the original portable services. New host services are appended and have separate size checks, so the portable ABI accepts both original and extended v1 tables.

`start` receives the host function table, the resolved path to the directory containing the manifest, and a writable state pointer. Store plugin-private state there and return `VEDIT_PLUGIN_OK` on success. A negative status reports failure. Install resources alongside the manifest and resolve them from `plugin_root`. Store user data and caches in writable user locations.

All host services and plugin callbacks run on the GUI thread. The host calls a plugin serially and delivers events after the current callback returns. Keep callbacks short and use the process service for long-running tools. Return errors across the C ABI as status codes and catch language exceptions or panics within the library.

All ABI strings are borrowed NUL-terminated UTF-8. The host copies plugin-supplied inputs during service calls. Copy any host event data or resource path you need after a callback. The host table and its opaque `context` stay valid through `stop`; calls are subject to the current lifecycle phase. Plugin state stays owned by the library. `stop` runs once for each successful start and also runs when a failed start returns non-null state. The host revokes remaining callbacks and cleans up UI and processes before releasing the library.

## Resource contributions

Schema 2 packages can omit `library` and contribute resources to a declared dependency through `contributions`. Nested objects define dotted lookup keys, with a package-relative file path at each leaf. For example, `"contributions": { "scala": { "profile": "profile.json" } }` declares `scala.profile`. The package utility and the host check that every declared resource resolves to a regular file inside the contributing plugin's directory. See [Plugin packages](PLUGIN_PACKAGE.md) for the manifest rules.

An ABI v1 provider checks `struct_size >= VEDIT_HOST_V1_RESOURCES_SIZE` and a non-null `visit_resources` before calling `visit_resources(context, "scala.profile", visitor, user_data)`. The host calls the visitor synchronously for each active plugin that depends directly on the caller and declares a file for the dotted key, in plugin-ID order. The visitor receives the contributing ID, its canonical absolute root, and the canonical absolute file path. These three strings last for the duration of the visitor call. An empty result returns `VEDIT_PLUGIN_OK`. Query from a project or command event after startup to see activated dependents.

Rust authors can use `Host::supports_resources()` and `Host::visit_resources(c"editor.palette", |resource| paths.push(resource.path.to_owned()))`. The safe visitor receives a `Resource` with borrowed `id`, `plugin_root` and `path` fields. Copy any field needed later. A host with an older or missing resource slot returns `HostError::Unavailable`. An available service with no matching resources returns `Ok(())` without invoking the visitor.

## Commands, docks, and events

Register commands, docks and controls through `add_command`, `add_panel` and `add_control` during `start`. IDs are local to the plugin and match `[A-Za-z0-9][A-Za-z0-9_.-]*`. A control ID is scoped to its panel. Registration takes effect as a unit on successful start. The host rolls back registrations from a rejected start.

The host provides `LABEL`, `BUTTON`, `INPUT`, and read-only multiline `TEXT` controls. `set_control_text` updates their displayed text, and `show_panel` opens a dock. The host owns the resulting widgets. Plugin callbacks receive these v1 events.

| Event | Payload |
| --- | --- |
| `COMMAND` | `id` identifies the registered command. |
| `CONTROL` | `panel_id` and `id` identify the button click or input submission. `text` contains submitted input. |
| `PROJECT_CHANGED` | `project_root` identifies the current project. |
| `ACTIVE_FILE_CHANGED` | `active_file` identifies the current editor file. |
| `DOCUMENT_SAVED` | `text` contains the path that was saved. |
| `PROCESS_EXITED` | `status` contains the exit code or a negative host status. |

Every event carries the `project_root` and `active_file` snapshot. An absent value is an empty string. The host sends initial project and active-file notifications after start. Plugins may ignore unknown event kinds.

## Native Qt6 docks

For an arbitrary Qt6 widget, check the host version, `struct_size >= VEDIT_HOST_V1_QT_PANEL_SIZE`, and a non-null `add_qt_panel` slot before using the service. Rust authors can use `Host::supports_qt_panels()` for the size and slot checks. The portable command and control services remain available on all v1 hosts, including those that omit the Qt extension.

Call `add_qt_panel(context, id, title, factory, user_data)` during `start`. The host creates a staging parent and calls the factory synchronously on the GUI thread. `parent_widget` is a borrowed opaque `QWidget*`. Return a newly constructed direct child converted to `QWidget*` before converting it to `void*`. Return null to fail registration. The factory borrows `user_data` for the call and returns without unwinding across the ABI. A plugin can register a native dock with its own Qt signals and slots and open it through `show_panel`. Portable controls belong to docks created with `add_panel`.

The host owns the returned widget and its Qt children. The host may reparent it into the dock at commit. Use a `QPointer` in C++ if you need to track the widget after registration. The plugin gives up manual deletion and ownership of the root widget after returning it. When a factory fails, the host destroys its staging parent and any children the factory created there. After a later start failure or on normal shutdown, the host synchronously destroys native widget content and staging parents before calling `stop` and releasing the shared library. This order keeps plugin widget destructors and Qt connections valid while they run. Connect signals with a widget-owned receiver context and tear down any external callbacks, timers and workers before the library is released.

Native Qt widgets require the same machine architecture and a compatible Qt6 and C++ runtime ABI. Build against the Qt6 SDK and compiler configuration used by the target VEdit build. The optional service carries raw Qt object pointers, so plugins supply the correct pointer and Qt object types at the boundary. A Rust author can use `unsafe Host::add_qt_panel` with a matching Qt bridge or binding and an `extern "C"` factory. The bridge must uphold the same parent, lifetime and unwind rules. The Rust SDK exposes Qt pointers only at this unsafe boundary.

## Asynchronous output

Use `start_process` and `stop_process` from event callbacks. Each plugin can own one active process. Supply the executable and working directory as separate strings, `argv` as an array of `argc` arguments excluding the executable, and optional `KEY=VALUE` overrides as a second counted array. The host resolves the executable using the effective host environment and starts it through the packaged runtime when available. The strings and arrays are needed only until the call returns. For a zero count the corresponding array pointer may be null.

The return status reports whether the host accepted the request. Process stdout and stderr flow to the editor's output surface, and the process eventually delivers `PROCESS_EXITED`. The event uses a negative status for a launch failure, crash, or cancellation. A plugin can use `write_output` for its own messages independently of process output.

## Packaged Linux process runtime

`vedit-linux-x86_64-v1` supplies the AppDir's private glibc loader, glibc family, C++ runtime and the Qt libraries used by the native host. Packaged `start_process` sets `VEDIT_PLUGIN_EXEC` to the absolute launcher path. The same entry point is available to shell, C++ and Rust subprocesses. Pass argv as separate arguments, preserving cwd, stdio and the process group.

```sh
"$VEDIT_PLUGIN_EXEC" -- /absolute/path/to/tool "$@"
```

Use the launcher at each dynamic descendant boundary. For example a shell launching Java uses the helper on the real Java ELF, and a Java or Scala tool starting an executable should use a wrapper that calls the helper. A host development build provides the system runtime and may leave `VEDIT_PLUGIN_EXEC` unset. In that case development wrappers can invoke their payload directly.

The helper recognizes standard GNU glibc dynamically linked x86-64 ELF executables and uses the bundled loader on the original executable path. ELF `$ORIGIN` continues to resolve beside that payload. Loader mode changes what `/proc/self/exe` identifies, so a tool locating its assets must support `argv[0]`, an explicit asset path or its own validated wrapper. Shebang scripts use their host interpreter and static x86-64 ELF runs directly. The launch removes `LD_*`, `GLIBC_TUNABLES`, and `LOCPATH` overrides and supplies the AppDir libraries through the loader's own argument. General VEdit shell, terminal and VCS use the host tool environment.

The launcher runs as the current user and uses the running Linux kernel and x86-64 CPU. Plugin-specific syscall, CPU and device requirements still apply. Compatibility testing in CentOS 7 userspace on a current Linux kernel exercises old userspace compatibility. Dependencies outside the AppDir must be supplied by the plugin or be compatible on the target. Use package-relative ELF runpaths for plugin-private libraries and keep caches and generated files in writable user locations.

## Build the examples on Linux

From the repository root, build the C++ dock with a C++17 compiler. The C++ source uses the same header as the editor.

```sh
mkdir -p target/plugin-examples
c++ -std=c++17 -fPIC -fvisibility=hidden -shared -I include \
    plugins/examples/cpp-panel/plugin.cpp -o target/plugin-examples/libvedit_cpp_panel.so
```

For Rust, use the dependency-free `vedit-plugin-sdk` crate in `plugins/sdk/rust`. Implement the `Plugin` trait, use `Host` and `Event` from the SDK, export the library entry point with `export_plugin!(MyPlugin, c"my-plugin")`, and set `crate-type = ["cdylib"]`. The provided Rust panel handles a command, button clicks, text input, active-file changes and saves. Rust developers can use `cargo +stable` if their default toolchain points at the repository's compiler-only toolchain.

```sh
CARGO_TARGET_DIR=target/plugin-examples cargo +stable build --locked --offline \
    --manifest-path plugins/Cargo.toml -p vedit-rust-panel
```

Create a separate install root for both examples, copy their manifests and libraries into its child directories, and start VEdit with the explicit path.

```sh
plugin_root="$PWD/target/plugin-examples/install"
install -Dm644 plugins/examples/cpp-panel/plugin.json "$plugin_root/cpp-panel/plugin.json"
install -Dm644 target/plugin-examples/libvedit_cpp_panel.so "$plugin_root/cpp-panel/libvedit_cpp_panel.so"
install -Dm644 plugins/examples/rust-panel/plugin.json "$plugin_root/rust-panel/plugin.json"
install -Dm644 target/plugin-examples/debug/libvedit_rust_panel.so "$plugin_root/rust-panel/libvedit_rust_panel.so"
VEDIT_PLUGIN_PATH="$plugin_root" target/qt6-host-build/src/app/vedit-app
```

The Qt6 hierarchy example is a plugin-defined two-column `QTreeWidget` with native selection. Build it with the Linux GCC toolchain and the target VEdit Qt6 SDK, then copy its manifest and library into the same install root.

```sh
c++ -std=c++17 -fPIC -fvisibility=hidden -fno-gnu-unique -shared -I include \
    $(pkg-config --cflags Qt6Widgets) plugins/examples/qt-tree/plugin.cpp \
    -o target/plugin-examples/libvedit_qt_tree.so $(pkg-config --libs Qt6Widgets)
install -Dm644 plugins/examples/qt-tree/plugin.json "$plugin_root/qt-tree/plugin.json"
install -Dm644 target/plugin-examples/libvedit_qt_tree.so "$plugin_root/qt-tree/libvedit_qt_tree.so"
```

Start VEdit and invoke **Show Qt Hierarchy** to open the native tree. The fixture can write lifecycle markers to a file named in `VEDIT_QT_TREE_TRACE`. Use `VEDIT_QT_TREE_MODE=start-fail` to exercise rollback after a successful registration or `factory-fail` to exercise cleanup after the factory creates a child and returns null. Both tests expect `widget-destroy`, `stop`, and `unload` in that order.
