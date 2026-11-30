//! Standalone navigation and native configuration against the packed slang-server.

use std::path::{Path, PathBuf};
use std::time::{Duration, Instant, SystemTime, UNIX_EPOCH};

use anyhow::{bail, Context, Result};
use vd_lsp::{
    LspBackend, LspConfig, PollOutcome, SessionHandle, SessionPhase, SessionRequest,
    SessionResponse,
};

const BUDGET: Duration = Duration::from_secs(8);

struct Standalone {
    root: PathBuf,
    server: PathBuf,
}

impl Standalone {
    fn new(tag: &str) -> Result<Option<Self>> {
        let bundled = Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../../packaging/runtime/out/AppDir/bin/slang-server");
        let server = std::env::var_os("VEDIT_SLANG_SERVER")
            .map(PathBuf::from)
            .unwrap_or(bundled);
        if !server.is_file() {
            eprintln!("SKIP: no slang-server binary (set VEDIT_SLANG_SERVER)");
            return Ok(None);
        }
        let stamp = SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos();
        let root = std::env::temp_dir().join(format!("vedit-{tag}-{}-{stamp}", std::process::id()));
        std::fs::create_dir(&root)?;
        let fixture = Self { root, server };
        std::fs::create_dir(fixture.root.join("home"))?;
        Ok(Some(fixture))
    }

    fn write(&self, path: &str, text: &str) -> Result<PathBuf> {
        let path = self.root.join(path);
        std::fs::create_dir_all(path.parent().context("fixture file has no parent")?)?;
        std::fs::write(&path, text)?;
        Ok(path)
    }

    fn start(&self, file: &Path) -> Result<SessionHandle> {
        self.start_with(vec![file.to_path_buf()], &self.server, [])
    }

    fn start_with<const N: usize>(
        &self,
        files: Vec<PathBuf>,
        server: &Path,
        extra_env: [(String, String); N],
    ) -> Result<SessionHandle> {
        let config = LspConfig::new(server.to_path_buf(), self.root.join("work"))
            .with_backend(LspBackend::Slang)
            .with_environment(
                extra_env
                    .into_iter()
                    .chain([(
                        "HOME".to_owned(),
                        self.root.join("home").to_string_lossy().into_owned(),
                    )])
                    .collect(),
            );
        let started = Instant::now();
        let session = SessionHandle::start(config, files)?;
        while started.elapsed() < BUDGET {
            let status = session.status();
            match status.phase {
                SessionPhase::Ready => {
                    println!(
                        "OBSERVED ready={:?} files-opened={}",
                        started.elapsed(),
                        status.files_opened
                    );
                    return Ok(session);
                }
                SessionPhase::Starting => std::thread::sleep(Duration::from_millis(15)),
                phase => bail!("standalone session {phase:?}: {}", status.message),
            }
        }
        bail!("standalone session initialization did not complete in {BUDGET:?}");
    }
}

impl Drop for Standalone {
    fn drop(&mut self) {
        if let Err(error) = std::fs::remove_dir_all(&self.root) {
            eprintln!("removing {}: {error}", self.root.display());
        }
    }
}

fn response(session: &SessionHandle, request: SessionRequest) -> Result<SessionResponse> {
    let id = session.request(request)?;
    let deadline = Instant::now() + BUDGET;
    loop {
        match session.poll(id) {
            PollOutcome::Pending if Instant::now() < deadline => {
                std::thread::sleep(Duration::from_millis(15));
            }
            PollOutcome::Ready(response) => return Ok(response),
            outcome => bail!("request {id} did not settle: {outcome:?}"),
        }
    }
}

fn definitions(
    session: &SessionHandle,
    file: &Path,
    text: &str,
    name: &str,
) -> Result<Vec<PathBuf>> {
    let (line, character) = text
        .lines()
        .enumerate()
        .find_map(|(line, text)| {
            text.find(name)
                .map(|column| (line, text[..column].encode_utf16().count()))
        })
        .context("definition token absent from fixture")?;
    let request = SessionRequest::Definition {
        file: file.to_path_buf(),
        line: u32::try_from(line)?,
        character: u32::try_from(character + name.len().min(4) - 1)?,
    };
    match response(session, request)? {
        SessionResponse::Locations(rows) => rows
            .into_iter()
            .map(|row| {
                row.uri
                    .to_file_path()
                    .map_err(|()| anyhow::anyhow!("not a file URI: {}", row.uri))
            })
            .collect(),
        other => bail!("unexpected definition response: {other:?}"),
    }
}

fn outline(session: &SessionHandle, file: &Path) -> Result<String> {
    match response(
        session,
        SessionRequest::DocumentSymbols {
            file: file.to_path_buf(),
        },
    )? {
        SessionResponse::Symbols(symbols) => Ok(format!("{symbols:?}")),
        other => bail!("unexpected outline response: {other:?}"),
    }
}

#[test]
fn standalone_adjacent_definition_survives_the_directory_entry_boundary() -> Result<()> {
    let Some(fixture) = Standalone::new("loose-cap")? else {
        return Ok(());
    };
    let text = "module top;\n  adjacent #(.WIDTH(2)) direct_child();\n  unrelated_decoy nested_child();\nendmodule\n";
    let top = fixture.write("work/top.sv", text)?;
    let child = fixture.write(
        "work/adjacent.sv",
        "module adjacent #(parameter WIDTH = 1); endmodule\n",
    )?;
    fixture.write("work/tree/decoy.sv", "module unrelated_decoy; endmodule\n")?;
    for index in 0..253 {
        fixture.write(
            &format!("work/unrelated_{index}.sv"),
            &format!("module unrelated_{index}; endmodule\n"),
        )?;
    }
    for count in [256, 257] {
        if count == 257 {
            fixture.write("work/adjacent.v", "module unrelated_decoy; endmodule\n")?;
        }
        let session = fixture.start(&top)?;
        session.set_build_context(Vec::new(), Vec::new())?;
        assert!(outline(&session, &top)?.contains("top"));
        let adjacent = definitions(&session, &top, text, "adjacent")?;
        println!("OBSERVED directory-entries={count} adjacent={adjacent:?}");
        assert_eq!(
            adjacent.as_slice(),
            std::slice::from_ref(&child),
            "directory-entries={count}"
        );
        let unrelated = definitions(&session, &top, text, "unrelated_decoy")?;
        println!("OBSERVED directory-entries={count} unrelated={unrelated:?}");
        assert!(unrelated.is_empty());
        let pid = session.status().server_pid;
        session.change_document(&top, text.replace("direct_child();", "direct_child()"))?;
        let deadline = Instant::now() + BUDGET;
        loop {
            let result = response(&session, SessionRequest::Diagnostics { file: top.clone() })?;
            if let SessionResponse::Diagnostics {
                rows,
                published: true,
            } = result
            {
                if rows.iter().any(|row| row.message.contains("expected ';'")) {
                    println!("OBSERVED unsaved diagnostic expected ';'");
                    break;
                }
            }
            if Instant::now() >= deadline {
                bail!("no diagnostic for unsaved missing semicolon");
            }
            std::thread::sleep(Duration::from_millis(15));
        }
        assert_eq!(std::fs::read_to_string(&top)?, text);
        assert_eq!(session.status().server_pid, pid);
        assert!(session.wait_for_stop());
    }
    Ok(())
}

#[cfg(unix)]
#[test]
fn standalone_keeps_native_build_and_nested_library_operands() -> Result<()> {
    use std::os::unix::fs::PermissionsExt;
    let Some(fixture) = Standalone::new("loose-native-build")? else {
        return Ok(());
    };
    let text = "module top;\n  logic [`NATIVE_WIDTH-1:0] data;\n  flagged from_flag(.flag_port(1'b0));\n  searched from_libdir(.search_port(1'b0));\nendmodule\n";
    let top = fixture.write("work/rtl/top.sv", text)?;
    fixture.write(
        "work/library/flag_file.sv",
        "module flagged(input logic flag_port); endmodule\n",
    )?;
    fixture.write(
        "work/search/searched.sv",
        "module searched(input logic search_port); endmodule\n",
    )?;
    fixture.write(
        "work/config/top.f",
        "../rtl/top.sv\n--libext .sv\n+define+NATIVE_WIDTH=11\n",
    )?;
    fixture.write(
        "work/config/nested/flags.f",
        "-v ../../library/flag_file.sv\n-y ../../search\n",
    )?;
    fixture.write("work/.slang/server.json", r#"{"build":"config/top.f","buildRelativePaths":true,"buildPattern":"config/{}.f","flags":"-F config/nested/flags.f"}"#)?;
    // The pinned server's shallow definition engine uses its index. The native
    // full compilation reports how many trees were loaded via the build inputs.
    let server_log = fixture.root.join("server.log");
    let wrapper = fixture.write(
        "server.sh",
        "#!/bin/sh\nexec \"$VD_TEST_SLANG\" \"$@\" 2>\"$VD_TEST_SLANG_LOG\"\n",
    )?;
    std::fs::set_permissions(&wrapper, std::fs::Permissions::from_mode(0o700))?;
    let aux = fixture.write("work/rtl/aux.sv", "module aux; endmodule\n")?;
    let session = fixture.start_with(
        vec![top.clone(), aux.clone()],
        &wrapper,
        [
            (
                "VD_TEST_SLANG".to_owned(),
                fixture.server.to_string_lossy().into_owned(),
            ),
            (
                "VD_TEST_SLANG_LOG".to_owned(),
                server_log.to_string_lossy().into_owned(),
            ),
        ],
    )?;
    let pid = session.status().server_pid;
    assert_eq!(session.status().files_opened, 2);
    assert!(outline(&session, &top)?.contains("11-1:0"));
    session.set_build_context(Vec::new(), Vec::new())?;
    assert!(outline(&session, &aux)?.contains("aux"));
    let symbols = outline(&session, &top)?;
    assert_eq!(session.status().server_pid, pid);
    let log = std::fs::read_to_string(&server_log)?;
    let builds: Vec<_> = log
        .lines()
        .filter(|line| line.contains("Creating ServerDriver with"))
        .collect();
    println!(
        "OBSERVED native width={} builds={builds:?}",
        symbols.contains("11-1:0")
    );
    assert!(
        symbols.contains("11-1:0"),
        "native build macro missing: {symbols}"
    );
    assert_eq!(
        builds,
        ["INFO: Creating ServerDriver with 3 trees"],
        "expected only the native startup build with top plus both libraries"
    );
    fixture.write(
        "work/rtl/late_adjacent.sv",
        "module late_adjacent; endmodule\n",
    )?;
    let changed = text.replace("endmodule", "late_adjacent standalone_only();\nendmodule");
    session.change_document(&top, changed.clone())?;
    assert!(
        definitions(&session, &top, &changed, "late_adjacent")?.is_empty(),
        "explicit native build must retain authority"
    );
    session.set_build_context(Vec::new(), vec!["NATIVE_WIDTH=17".to_owned()])?;
    assert!(outline(&session, &top)?.contains("17-1:0"));
    println!("OBSERVED explicit context overrides native width with 17");
    assert!(session.wait_for_stop());
    Ok(())
}

#[test]
fn standalone_tab_switch_keeps_unopened_adjacent_dependencies() -> Result<()> {
    let Some(fixture) = Standalone::new("loose-tabs")? else {
        return Ok(());
    };
    let top_text = "module top;\n  top_child a();\n  tree_decoy bad();\nendmodule\n";
    let aux_text = "module aux;\n  aux_child b();\nendmodule\n";
    let top = fixture.write("work/top.sv", top_text)?;
    let aux = fixture.write("work/aux.sv", aux_text)?;
    let top_child = fixture.write("work/child.sv", "module top_child; endmodule\n")?;
    let aux_child = fixture.write("work/aux_child.sv", "module aux_child; endmodule\n")?;
    fixture.write("work/tree/tree_decoy.sv", "module tree_decoy; endmodule\n")?;
    let session = fixture.start_with(vec![top.clone(), aux.clone()], &fixture.server, [])?;
    let pid = session.status().server_pid;
    assert_eq!(session.status().files_opened, 2);
    let before = definitions(&session, &top, top_text, "top_child")?;
    session.set_build_context(Vec::new(), Vec::new())?;
    assert!(outline(&session, &aux)?.contains("aux"));
    let switched = definitions(&session, &aux, aux_text, "aux_child")?;
    let after = definitions(&session, &top, top_text, "top_child")?;
    let excluded = definitions(&session, &top, top_text, "tree_decoy")?;
    println!("OBSERVED same-process tabs before={before:?} switched={switched:?} after={after:?} excluded={excluded:?}");
    assert_eq!(before.as_slice(), std::slice::from_ref(&top_child));
    assert_eq!(switched, [aux_child]);
    assert_eq!(after, [top_child]);
    assert!(excluded.is_empty());
    assert_eq!(session.status().server_pid, pid);
    assert!(session.wait_for_stop());
    Ok(())
}

#[test]
fn standalone_finds_newly_typed_adjacent_definitions_on_the_same_server() -> Result<()> {
    let Some(fixture) = Standalone::new("loose-live")? else {
        return Ok(());
    };
    let initial = "module active;\n  ready_known a();\nendmodule\n";
    let changed = "module active;\n  ready_known a();\n  /* 😀 */ late_known b();\n  absent_type c();\nendmodule\n";
    let top = fixture.write("work/active.sv", initial)?;
    let ready = fixture.write("work/ready_known.sv", "module ready_known; endmodule\n")?;
    fixture.write(
        "work/tree/absent_type.sv",
        "module absent_type; endmodule\n",
    )?;
    for (count, filename) in [(0, "other_name.sv"), (260, "late_known.sv")] {
        let late = fixture.write(
            &format!("work/{filename}"),
            "module late_known; endmodule\n",
        )?;
        for i in 0..count {
            fixture.write(
                &format!("work/filler_{i}.sv"),
                &format!("module filler_{i}; endmodule\n"),
            )?;
        }
        let session = fixture.start(&top)?;
        let pid = session.status().server_pid;
        assert_eq!(
            definitions(&session, &top, initial, "ready_known")?.as_slice(),
            std::slice::from_ref(&ready)
        );
        session.change_document(&top, changed.to_owned())?;
        let control = definitions(&session, &top, changed, "ready_known")?;
        let typed = definitions(&session, &top, changed, "late_known")?;
        let absent = definitions(&session, &top, changed, "absent_type")?;
        assert_eq!(std::fs::read_to_string(&top)?, initial);
        std::fs::write(&top, changed)?;
        let saved = definitions(&session, &top, changed, "late_known")?;
        println!("OBSERVED fillers={count} known={control:?} typed={typed:?} absent={absent:?} saved={saved:?}");
        assert_eq!(control.as_slice(), std::slice::from_ref(&ready));
        assert_eq!(typed.as_slice(), std::slice::from_ref(&late));
        assert_eq!(saved.as_slice(), std::slice::from_ref(&late));
        assert!(absent.is_empty());
        assert_eq!(session.status().server_pid, pid);
        assert!(session.wait_for_stop());
        std::fs::write(&top, initial)?;
        std::fs::remove_file(late)?;
    }
    Ok(())
}

#[test]
fn standalone_keeps_explicit_index_roots_without_the_implicit_workspace_crawl() -> Result<()> {
    let Some(fixture) = Standalone::new("loose-native-index")? else {
        return Ok(());
    };
    let text = "module top;\n  chosen a();\n  excluded b();\n  unrelated c();\nendmodule\n";
    let top = fixture.write("work/rtl/top.sv", text)?;
    let chosen = fixture.write("library/mod_file.sv", "module chosen; endmodule\n")?;
    fixture.write("library/hidden/excluded.sv", "module excluded; endmodule\n")?;
    fixture.write("work/other/unrelated.sv", "module unrelated; endmodule\n")?;
    fixture.write(
        "home/.slang/server.json",
        r#"{"index":[{"dirs":["../library"],"excludeDirs":["./../library/hidden"]}]}"#,
    )?;
    let session = fixture.start(&top)?;
    let chosen_locations = definitions(&session, &top, text, "chosen")?;
    let excluded_locations = definitions(&session, &top, text, "excluded")?;
    let unrelated_locations = definitions(&session, &top, text, "unrelated")?;
    fixture.write(
        "work/rtl/late_adjacent.sv",
        "module late_adjacent; endmodule\n",
    )?;
    let changed = text.replace("  unrelated c();", "  late_adjacent c();");
    session.change_document(&top, changed.clone())?;
    assert!(
        definitions(&session, &top, &changed, "late_adjacent")?.is_empty(),
        "explicit native index must retain authority"
    );
    println!("OBSERVED explicit-index chosen={chosen_locations:?} excluded={excluded_locations:?} unrelated={unrelated_locations:?}");
    assert_eq!(chosen_locations, [chosen]);
    assert!(excluded_locations.is_empty());
    assert!(unrelated_locations.is_empty());
    assert!(session.wait_for_stop());
    Ok(())
}
