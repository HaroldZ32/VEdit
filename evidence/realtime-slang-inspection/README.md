# Inspect the realtime Slang filelist

Open a source file, then choose **Project → Show Realtime Slang Filelist…** (**工程 → 查看实时 Slang 文件清单…**). The dialog shows the active document, scope and absolute path to the build file acknowledged by the current Slang server. Use **Copy Contents** or **Find in input**. The selector opens the generated `-C` unit for a source or the targets of VEdit’s private library aliases. Project `-y` options are counted separately from VEdit’s private `-y` directory.

The inspection reads the session’s acknowledged `slang.setBuildFile` payload and the selected app-generated file. A queued build, a failed session and standalone analysis without a generated build file each have their own status. The active-document check suppresses an old snapshot while another tab establishes its scope. **Refresh** requests a new local snapshot.

## Packaged replay

A Linux x86_64 scratch AppImage was rebuilt with the inspector, the Chinese translation, and the verified runtime from the editor-diagnostics test package. Its SHA-256 is `ec30f140da3fa14d621f361dd119b1a3466cd35fd0600ca3c3c309c390e94438`. The Rust archive SHA-256 is `bf31a365b20251446bf76aae25032435ee84d6b2b849e520a0f9dc98bea19be0`. [Native receipt](native-receipt.txt)

- Both synthetic projects restored an imported top filelist nested through three lowercase `-f` levels, with no user `-y`. The dialog path and copied content matched the server’s `context.f` byte for byte in each project.
- In the first project, `RTL/active.sv` used `RTL/SUB/file_b.sv` as a primary operand. The private `QA_INNER.sv` alias resolved to the explicit `RTL/SUB/file_a.sv`. Opening `file_a.sv` in the same window produced a different acknowledged build file that named it as a primary operand.
- The ordered fixture’s native selector copied the exact generated `-C` file naming `rtl/ordered_payload.sv` and all three private symlink targets. The Rust health regression also compared the inspection with the file read by the mock transport, held back an acknowledgment, and checked that a timed-out context was withheld until retry succeeded.

The tests used isolated native xcb sessions, synthetic HDL and extraction mode. The replay driver stopped its scratch launchers after capturing the dialogs. Unredacted synthetic captures and logs are kept in the task’s ignored build directory.
