# Realtime Slang declaration and conditional IO compatibility

A named-top project with three lowercase `-f` hops, 1,207 explicit `.sv` sources and no declared `-y` reproduces both sides of the regression. The fixture has an active-file signal guarded by a macro from an earlier header, a separate conditional IO module, and a shared source containing both a guard-hidden module and a conditional IO module. The selected top retains 1,206 independent catalog modules. [Native diagnostics and acknowledged compiler inputs](native-receipt.txt) · [Fingerprints](checksums.txt)

| Build | Guarded module | Conditional input and output ports | Conditional signal in the active buffer |
| --- | --- | --- | --- |
| `1f23ae53…` | False unknown | Resolved | Resolved |
| Official v0.7.0 | Missing under the ordered compiler policy | Resolved | Resolved |
| `8ee039cd…` | Resolved | False missing ports | False undeclared identifier |
| Repaired runtime | Resolved | Resolved | Resolved |

The independent catalog records the existence of a declaration. Its clean or partial status alone cannot establish which macros were in scope at an owner's position. Realtime Slang now asks its compiler for the effective ordered prefix of the sources actually needed for the active compilation and caches the confirmed selections per project snapshot. The prefix retains possible macro mutators, including includes, definitions, removals, expansion and opaque inputs. Plain sources and sources with only balanced literal conditional directives need no macro replay. A timed-out optional project-wide probe does not turn into an explicit provider failure.

For each required owner, Slang preprocesses the actual candidate macro state and checks that all its catalogued declarations remain visible and that the selection does not introduce a declaration assigned to another owner. A conflicting set is split and its compatible groups checked separately. In the shared source, this removes the masking macro and retains the unrelated IO feature. The bundled server needs the accepted active-file macros for its focused parse. Other source units explicitly restore their own state in `-C`, including macro removals and definitions from the filelist. The after-owner macro stays absent from the child even when it is in scope for the active file.

A final Xvfb replay on a cached named-top project produced only the four intended errors. They cover the invalid port spelling, a port disabled by `undef`, a port whose macro is defined after the owner and the genuine unknown module. The unsaved edit changed the spelling reported by Slang, and the editor buffer was checked against the expected bytes while the original source checksum stayed unchanged. A separate clean independent catalog reopened its existing module with the correct IO body on edit. The Project menu showed the acknowledged build file both on open and on edit, and its copied bytes matched the runtime file. A traced replay of the independent shared-owner fixture started the bundled language server and left only three intended errors. [Native receipts](native-receipt.txt)

All 27 targeted Qt tests and 20 ABI checks passed. The native tests include filelist-defined macros, an earlier `undef` that removes a filelist define, late definitions, real missing modules and ports, and earlier include, alias and timeout regressions. HDL, names and graphical test inputs are synthetic. The user's exact macro origin and live context remain unverified. [Regression receipts](regressions.log)
