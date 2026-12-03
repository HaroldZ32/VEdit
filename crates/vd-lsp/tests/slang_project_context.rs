use std::path::{Path, PathBuf};
use std::time::{Duration, Instant, SystemTime, UNIX_EPOCH};

use anyhow::{bail, ensure, Result};
use vd_lsp::{
    LspBackend, LspConfig, PollOutcome, SessionHandle, SessionPhase, SessionRequest,
    SessionResponse,
};

const BUDGET: Duration = Duration::from_secs(15);

const TOP: &str = "module top; child u_child(.data(1'b0)); unrelated u_known(); endmodule\n";
const EDITED_TOP: &str =
    "module top; child edited_child(.data(1'b1)); unrelated u_known(); endmodule\n";

struct Fixture(PathBuf);

impl Fixture {
    fn new() -> Result<Self> {
        let stamp = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
        let path =
            std::env::temp_dir().join(format!("vd-lsp-slang-{}-{stamp}", std::process::id()));
        std::fs::create_dir(&path)?;
        let fixture = Self(path);
        std::fs::create_dir(fixture.0.join("rtl"))?;
        std::fs::create_dir(fixture.0.join("include dir"))?;
        std::fs::write(fixture.0.join("rtl/macros.v"), "`define DEVICE_ENABLE 1\n")?;
        std::fs::write(
            fixture.0.join("include dir/ports.svh"),
            "`define PORT_WIDTH 1\n",
        )?;
        std::fs::write(
            fixture.0.join("rtl/child.sv"),
            "`include \"ports.svh\"\n`ifdef DEVICE_ENABLE\nmodule child(input logic [`PORT_WIDTH-1:0] data); endmodule\n`endif\n",
        )?;
        std::fs::write(
            fixture.0.join("unrelated.sv"),
            "module unrelated; endmodule\n",
        )?;
        std::fs::write(
            fixture.0.join("outside_list.sv"),
            "module outside_list; endmodule\n",
        )?;
        std::fs::write(fixture.0.join("top.sv"), TOP)?;
        Ok(fixture)
    }

    fn start(&self, binary: &Path, define: bool) -> Result<SessionHandle> {
        let sources = ["rtl/macros.v", "rtl/child.sv", "top.sv", "unrelated.sv"]
            .map(|path| self.0.join(path));
        let config = LspConfig::new(binary, &self.0)
            .with_backend(LspBackend::Slang)
            .with_initial_document(self.0.join("top.sv"))
            .with_project_index(&sources)?;
        let session = SessionHandle::start(config, sources.into())?;
        let defines = if define {
            vec!["DEVICE_ENABLE=1".to_string()]
        } else {
            Vec::new()
        };
        session.set_build_context(vec![self.0.join("include dir")], defines)?;
        let deadline = Instant::now() + BUDGET;
        loop {
            let status = session.status();
            if status.build_context_ready {
                return Ok(session);
            }
            if status.phase == SessionPhase::Failed || Instant::now() >= deadline {
                bail!("Slang build context did not become ready: {status:?}");
            }
            std::thread::sleep(Duration::from_millis(20));
        }
    }
}

impl Drop for Fixture {
    fn drop(&mut self) {
        if let Err(error) = std::fs::remove_dir_all(&self.0) {
            eprintln!("cannot remove Slang project fixture: {error}");
        }
    }
}

fn diagnostics_after_edit(session: &SessionHandle, file: &Path, text: &str) -> Result<Vec<String>> {
    session.change_document(file, text.to_string())?;
    let deadline = Instant::now() + BUDGET;
    while Instant::now() < deadline {
        let id = session.request(SessionRequest::Diagnostics { file: file.into() })?;
        loop {
            match session.poll(id) {
                PollOutcome::Pending if Instant::now() < deadline => {
                    std::thread::sleep(Duration::from_millis(20));
                }
                PollOutcome::Ready(SessionResponse::Diagnostics {
                    rows,
                    published: true,
                }) => {
                    return Ok(rows
                        .into_iter()
                        .filter(|row| row.severity == Some(1))
                        .map(|row| row.message)
                        .collect());
                }
                PollOutcome::Ready(SessionResponse::Diagnostics {
                    published: false, ..
                }) => break,
                other => bail!("Slang diagnostic request failed: {other:?}"),
            }
        }
        std::thread::sleep(Duration::from_millis(20));
    }
    bail!(
        "timed out waiting for actual Slang diagnostics: {}",
        file.display()
    );
}

#[test]
fn registered_module_dependencies_survive_real_live_edits() -> Result<()> {
    let Some(binary) = std::env::var_os("VEDIT_TEST_PATCHED_SLANG_SERVER") else {
        eprintln!("SKIP: set VEDIT_TEST_PATCHED_SLANG_SERVER to the patched release artifact");
        return Ok(());
    };
    let binary = PathBuf::from(binary).canonicalize()?;
    let project = Fixture::new()?;
    let top = project.0.join("top.sv");
    let session = project.start(&binary, true)?;
    ensure!(session.status().files_opened == 1);
    let known = diagnostics_after_edit(&session, &top, EDITED_TOP)?;
    ensure!(known.is_empty(), "dirty known dependency: {known:?}");
    println!("known gated child resolved after dirty edit");

    for name in ["outside_list", "absent"] {
        let expected = format!("unknown module '{name}'");
        let changed = EDITED_TOP.replace("unrelated u_known", &format!("{name} u_known"));
        let messages = diagnostics_after_edit(&session, &top, &changed)?;
        ensure!(
            messages.iter().any(|row| row.contains(&expected)),
            "{messages:?}"
        );
        ensure!(!messages
            .iter()
            .any(|row| row.contains("unknown module 'child'")));
        println!("scope/missing control: {messages:?}");
    }
    let child = project.0.join("rtl/child.sv");
    let child_text = std::fs::read_to_string(&child)?;
    let messages = diagnostics_after_edit(&session, &child, &format!("{child_text}// edited\n"))?;
    ensure!(
        messages.is_empty(),
        "include/width in dirty child: {messages:?}"
    );
    println!("dirty child uses its header from an include path containing a space");

    let syntax = EDITED_TOP.replace(".data(1'b1)", ".data(1'b1) +");
    let messages = diagnostics_after_edit(&session, &top, &syntax)?;
    ensure!(
        messages.iter().any(|row| row.contains("expected")),
        "{messages:?}"
    );
    ensure!(std::fs::read_to_string(&top)? == TOP);
    println!("dirty syntax without a disk edit: {messages:?}");
    ensure!(session.wait_for_stop());

    let session = project.start(&binary, false)?;
    let messages = diagnostics_after_edit(&session, &top, EDITED_TOP)?;
    ensure!(
        messages
            .iter()
            .any(|row| row.contains("unknown module 'child'")),
        "{messages:?}"
    );
    println!("removed project macro: {messages:?}");
    ensure!(session.wait_for_stop());
    Ok(())
}
