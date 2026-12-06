# Cross-root plugin dependency protection

The observations below record the pre-retirement dependency fixtures.

Default-root package commands and the Qt host use the same canonical root order and manifest scanner. The package utility snapshots valid manifests from the roots visible in its environment, applies the proposed change in memory, and checks the resulting dependency graph before publishing. It refuses a change that would break another plugin's previously satisfied dependencies. It also checks the incoming package's own dependencies. An explicit `--root` uses only that root.

The [CLI log](cli.txt) shows that the old CLI removed an active dependency from the managed root. The repaired CLI refuses to remove Scala or replace it with an incompatible version while Chisel in `VEDIT_PLUGIN_PATH` depends on it. The same checks preserve the installed files on refusal, honor a valid higher-priority Scala provider, and preserve a managed root's precedence when an alias lists it earlier. A missing dependency in an unrelated candidate and a preexisting cycle leave unrelated installs possible. A package in the dependency cycle still fails its own replacement check. An explicit override to the managed root permits the change when there are no local dependants.

The [Qt host test](host.txt) passed after moving discovery to the shared implementation. Protection covers the roots visible to the CLI and their state at the time of its check.
