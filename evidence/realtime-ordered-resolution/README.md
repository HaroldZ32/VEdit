# Realtime ordered module resolution

Two nested-filelist projects reproduced the same difference between the official v0.7.0 AppImage and `4a451ab`. One has 65 ordered providers for the macro that exposes the child declaration. The other uses a macro to compute the included header. Both baselines preserved genuine diagnostics for `missing_child`. The private AppDir rebuilt from the T28 and T29 source snapshot with this repair matched v0.7.0 for both cases. [Native replay](native-receipt.txt) · [Fingerprints](checksums.txt)

| Build | Saved parent | Unsaved port rename | Genuine missing module |
| --- | --- | --- | --- |
| Official v0.7.0 | Invalid `bad_saved` port at 2:33 | Invalid `bad_after` port at 2:33 | `missing_child` at 3:3 |
| `4a451ab` | Unknown `ordered_child` at 2:3 | Unknown `ordered_child` at 2:3 | `missing_child` at 3:3 |
| Repaired AppDir | Invalid `bad_saved` port at 2:33 | Invalid `bad_after` port at 2:33 | `missing_child` at 3:3 |

Slang reads the entire relevant ordered macro-provider list from the existing private command file. For macro-computed includes, background project preparation asks Slang for the effective macro state of the preceding imported sources, then preprocesses the original source in an isolated compilation unit to discover the declaration. That step respects function-like macros, include search, conditions inside the expanded header and explicit macro removal. The resulting index is reused across edits and ordinary macro-preparation retries for the same project scope. A traced saved open and edit issued one full prefix capture. The compiler must still prove a unique visible owner and preserve the catalogued declarations in a shared source before it is admitted.

The older 8/4 candidate counts left only eight of ten eligible sources loaded when one name had six lexical candidates. The older 16-source protection count left one of 17 known guarded sources in an ordered unit that hid its declaration. The fixed tests recover ten sources and protect all 17. Candidate discovery, resolution and guard protection retain their respective two-second worker budgets. Inconclusive probes retain the compiler's existing diagnostics. [Red and green tests](regressions.log)

The final private build passed all 16 targeted Qt CTests and all 20 ABI checks. The regression run included the mixed macro and shared-owner cases and an 8,200-file provider lookup. A native replay of the T29 control still navigated to `shared.svh:2:8` and reported both invalid-port and true unknown-module diagnostics. Native replays checked that the saved parent checksum was preserved. The projects are synthetic. The user's source tree and exact compiler context were unavailable.
