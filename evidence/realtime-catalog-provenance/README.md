# Realtime compilation preserves recorded independent declarations

The exact `1f23ae53…` AppImage reproduced a false unknown module with a selected top, three nested lowercase `-f` directives, 1,205 explicitly listed lowercase `.sv` sources and zero declared library directories. The input used source-defined macros. The selected top `qa_root` reaches 1,204 module definitions, including a branch with 1,200 guarded children. The failing source `qa_late_child` has lowercase module and instance names and uppercase internal identifiers. [Native receipts](native-receipt.txt) · [Fingerprints](checksums.txt)

| Build on the same named-top project | Saved parent | Unsaved port rename | Genuine unknown |
| --- | --- | --- | --- |
| Exact baseline | Unknown `qa_late_child` at 2:1 | Unknown `qa_late_child` at 2:1 | `qa_true_missing` at 3:1 |
| Repaired AppDir | Invalid `bad_saved` port at 2:32 | Invalid `bad_after` port at 2:32 | `qa_true_missing` at 3:1 |

Go to Definition opened `late_payload.sv:2:8` in both applications. The original generated Slang build file included the correct physical owner through `-C`. Its generated macro prelude defined `T48_HIDE_DECLARATIONS` and suppressed the declaration. The partial independent catalog had already found the declaration. The global compatibility probe reached its time bound before the late owner and the previous default applied the ordered macro state anyway. The repaired build file keeps the owner as an independent operand. It still carries VEdit's private on-demand library directory.

A paired Auto-top fixture moves the same physical owner from immediately after the macro provider to after 1,200 guarded sources. The baseline reports the correct port error in the early ordering and the false unknown in the late ordering. An explicit top containing only the target and parent produces a two-module catalog, and the baseline reaches the port error before its probe expires. The official v0.7.0 ordered compiler policy on the Auto-top comparison has one catalog module and does not find the guarded declaration. The repaired Auto-top comparison retains 1,202 catalog modules and the correct error on both a cold launch and a cached reopen. Saved source checksums stayed unchanged in the native replays.

Realtime preparation now keeps the chosen independent interpretation of catalogued owners unless Slang's preprocessing confirms that the ordered macro state retains every declared module for that owner. The two-second worker budget still applies. Explicit macro-provider failures retain the existing project diagnostics availability reporting and retry behavior. The deterministic deadline test went from 17 masking ordered units to zero while retaining all 17 source operands. All 19 targeted Qt tests passed, including mixed scopes, computed includes, alias ownership and explicit macro-provider failure recovery. [Regression tests](regressions.log)

The source files and names are synthetic. The exact cause in the user's unavailable source tree and live project configuration remains unverified.
