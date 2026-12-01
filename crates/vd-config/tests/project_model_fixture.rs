//! The repository-owned Verilog fixture, expanded through the real project
//! model (`vd_config::Loader`), must match the checked-in expectations.
//!
//! `tests/fixtures/verilog-project` (task T14) documents itself as the project
//! root and pins the `.f` semantics in `expected/`. This test is the Rust-service
//! half of acceptance AC-S1.3: the same expectations the acceptance script
//! compares by hand are compared here on the code path the C ABI exports
//! (`vd-config` -> `crates/vd-ffi/src/project.rs`).
//!
//! `scripts/verify-fixture.sh` expands the filelists in bash; this test proves
//! the Rust project model returns the same lists, and — importantly — that the
//! fixture folder resolves to itself as the project root even though it lives
//! inside the VEdit git checkout (its own `vedit.toml`, so
//! `RootSource::VeditToml`).
//!
//! CONTRACT CHANGE (2026-11-18 file-set decision, A-5): the fixture used to be
//! rooted by its root-level `.f` alone (`RootSource::Filelist`). A root-level
//! `.f` is no longer auto-discovered, so the fixture declares
//! `[project] filelists = ["project.f"]` in `vedit.toml` (and opts into the
//! legacy `auto_discover` switch to keep the 11-file acceptance set). The
//! expanded lists are unchanged; only the root marker is.

use std::path::{Path, PathBuf};

use anyhow::{bail, Result};
use vd_config::{Env, Loader, RootSource, WarningCode};

fn write(path: &Path, text: &str) -> Result<()> {
    if let Some(parent) = path.parent() {
        std::fs::create_dir_all(parent)?;
    }
    std::fs::write(path, text)?;
    Ok(())
}

fn fixture_root() -> Result<PathBuf> {
    let path = Path::new(env!("CARGO_MANIFEST_DIR")).join("../../tests/fixtures/verilog-project");
    Ok(std::fs::canonicalize(&path)?)
}

fn expected_lines(root: &Path, name: &str) -> Result<Vec<String>> {
    let text = std::fs::read_to_string(root.join("expected").join(name))?;
    Ok(text
        .lines()
        .map(str::trim)
        .filter(|line| !line.is_empty())
        .map(str::to_string)
        .collect())
}

fn relative(path: &Path, root: &Path) -> String {
    path.strip_prefix(root)
        .unwrap_or(path)
        .to_string_lossy()
        .replace('\\', "/")
}

fn rendered_defines(defines: &[vd_config::Define]) -> Vec<String> {
    defines
        .iter()
        .map(|define| match &define.value {
            Some(value) => format!("{}={value}", define.name),
            None => define.name.clone(),
        })
        .collect()
}

fn load(root: &Path) -> Result<vd_config::Loaded> {
    let temp = tempfile::tempdir()?;
    let home = temp.path().join("home");
    let exe_dir = temp.path().join("payload/usr/bin");
    std::fs::create_dir_all(&home)?;
    std::fs::create_dir_all(&exe_dir)?;
    let env = Env::from_pairs([
        ("HOME".to_string(), home.display().to_string()),
        (
            "XDG_CONFIG_HOME".to_string(),
            home.join(".config").display().to_string(),
        ),
    ]);
    Loader::new(root).with_env(env).with_exe_dir(exe_dir).load()
}

#[test]
fn the_repository_fixture_expands_to_the_checked_in_expectations() -> Result<()> {
    let root = fixture_root()?;
    let loaded = load(&root)?;

    assert_eq!(
        loaded.project.root, root,
        "the fixture folder is its own project root (it is nested inside the VEdit git checkout)"
    );
    assert_eq!(loaded.project.root_source, RootSource::VeditToml);

    let mut files = Vec::new();
    for filelist in &loaded.project.filelists {
        for entry in &filelist.entries {
            files.push(relative(entry, &root));
        }
    }
    assert_eq!(
        files,
        expected_lines(&root, "files.txt")?,
        "expanded file list"
    );

    let incdirs: Vec<String> = loaded
        .project
        .include_dirs
        .iter()
        .map(|dir| relative(dir, &root))
        .collect();
    assert_eq!(
        incdirs,
        expected_lines(&root, "incdirs.txt")?,
        "include dirs"
    );

    assert_eq!(
        rendered_defines(&loaded.project.defines),
        expected_lines(&root, "defines.txt")?,
        "defines"
    );

    // Diagnostics are actionable: a line-scoped warning names the .f file and a
    // real line inside it, so the UI can point at the bad entry.
    for warning in &loaded.warnings {
        let Some(file) = &warning.file else {
            continue;
        };
        if !file.exists() {
            bail!(
                "warning {:?} names a path that does not exist: {}",
                warning.code,
                file.display()
            );
        }
        if let Some(line) = warning.line {
            assert!(line >= 1, "line numbers are 1-based: {warning:?}");
            let text = std::fs::read_to_string(file)?;
            assert!(
                (line as usize) <= text.lines().count(),
                "warning {:?} points at line {line} of {} but that file has {} lines",
                warning.code,
                file.display(),
                text.lines().count()
            );
        }
    }

    let duplicate = loaded
        .warnings
        .iter()
        .find(|warning| warning.code == WarningCode::FilelistDuplicateEntry);
    let Some(duplicate) = duplicate else {
        bail!("the fixture's duplicate entry must be reported");
    };
    assert!(
        duplicate
            .file
            .as_deref()
            .is_some_and(|file| file.ends_with("filelists/extra.f")),
        "the duplicate warning must name the filelist it came from, got {:?}",
        duplicate.file
    );
    assert!(
        duplicate.line.is_some(),
        "the duplicate warning must name a line"
    );

    // CONTRACT CHANGE (filelist -v/-y support): `-y rtl/lib` in `project.f` is
    // now parsed as a library search directory rather than skipped as an unknown
    // simulator token (`+libext+.v+.sv` remains unknown). Since `rtl/lib` does
    // not exist in the fixture, it emits `FilelistMissing` on `project.f:22`
    // while keeping the entry in `loaded.project.lib_dirs` (and never in `files`).
    let unknown: Vec<_> = loaded
        .warnings
        .iter()
        .filter(|warning| warning.code == WarningCode::FilelistUnknownToken)
        .collect();
    assert_eq!(
        unknown.len(),
        1,
        "only +libext+.v+.sv remains a simulator-only unknown token: {unknown:?}"
    );
    let found = &unknown[0];
    assert!(
        found.message.contains("+libext+.v+.sv"),
        "expected +libext+.v+.sv warning, got {:?}",
        found.message
    );
    assert!(
        found
            .file
            .as_deref()
            .is_some_and(|file| file.ends_with("project.f")),
        "the unknown-token warning must name project.f, got {:?}",
        found.file
    );
    assert!(
        found.line.is_some(),
        "the unknown-token warning must name a line"
    );

    let lib_dirs: Vec<String> = loaded
        .project
        .lib_dirs
        .iter()
        .map(|dir| relative(dir, &root))
        .collect();
    assert_eq!(lib_dirs, vec!["rtl/lib"]);
    assert!(
        loaded.warnings.iter().any(|warning| {
            warning.code == WarningCode::FilelistMissing
                && warning
                    .file
                    .as_deref()
                    .is_some_and(|file| file.ends_with("project.f"))
                && warning.line == Some(22)
                && warning.message.contains("rtl/lib")
        }),
        "missing -y directory must be reported at project.f:22: {:?}",
        loaded.warnings
    );

    Ok(())
}

/// A-2/A-5 on the repository fixture: its `vedit.toml` declares the filelist
/// explicitly AND opts into the legacy `auto_discover` switch, so the old
/// 11-file set (the 7 declared sources plus the 4 `.vh` headers the recursive
/// scan finds) is still reproducible here — the C++ acceptance suite asserts
/// the same 11 files through the C ABI.
#[test]
fn the_fixture_reproduces_the_legacy_eleven_file_set() -> Result<()> {
    let root = fixture_root()?;
    let loaded = load(&root)?;
    assert!(
        loaded.config.project.auto_discover,
        "the fixture's vedit.toml must opt into the legacy file set"
    );

    let expansion = vd_config::project::expand(&root, &[], &[], &[])?;
    let files: Vec<String> = expansion
        .files
        .iter()
        .map(|file| relative(file, &root))
        .collect();
    assert_eq!(
        files.len(),
        11,
        "7 declared sources + 4 scanned headers: {files:?}"
    );
    let declared = expected_lines(&root, "files.txt")?;
    assert_eq!(
        &files[..declared.len()],
        &declared[..],
        "the declared filelist order comes first"
    );
    let scanned: Vec<String> = files[declared.len()..].to_vec();
    assert_eq!(
        scanned,
        vec![
            "inc/defs.vh",
            "inc/generated/width.vh",
            "rtl/include/rtl_defs.vh",
            "tb/include/tb_defs.vh",
        ],
        "then the sorted recursive scan"
    );
    Ok(())
}

#[test]
fn bad_entries_name_the_filelist_file_and_line() -> Result<()> {
    let temp = tempfile::tempdir()?;
    let root = temp.path().join("bad-project");
    write(
        &root.join("project.f"),
        "+define+1BAD=1\n+libext+.v\n-f missing.f\nrtl/a.sv\n",
    )?;
    write(&root.join("rtl/a.sv"), "module a; endmodule\n")?;
    // CONTRACT CHANGE (2026-11-18 file-set decision, A-5): the broken filelist
    // is declared explicitly; a root-level `.f` is not auto-discovered anymore.
    write(
        &root.join("vedit.toml"),
        "[project]\nfilelists = [\"project.f\"]\n",
    )?;

    let loaded = load(&root)?;
    let root_absolute = std::path::absolute(&root)?;
    assert_eq!(loaded.project.root, root_absolute);
    assert_eq!(loaded.project.root_source, RootSource::VeditToml);
    assert_eq!(
        loaded.project.filelists[0].entries,
        vec![root_absolute.join("rtl/a.sv")],
        "the well-formed entry survives its broken siblings"
    );

    let filelist = root_absolute.join("project.f");
    let expect = |code: WarningCode, line: u32, needle: &str| -> Result<()> {
        let found = loaded.warnings.iter().find(|warning| {
            warning.code == code
                && warning.file.as_deref() == Some(filelist.as_path())
                && warning.line == Some(line)
        });
        let Some(found) = found else {
            bail!(
                "missing diagnostic {code:?} for {}:{line}; got {:#?}",
                filelist.display(),
                loaded.warnings
            );
        };
        assert!(
            found.message.contains(needle),
            "warning {code:?} does not explain the bad entry: {}",
            found.message
        );
        Ok(())
    };

    expect(WarningCode::FilelistDefineInvalid, 1, "define")?;
    expect(WarningCode::FilelistUnknownToken, 2, "+libext+.v")?;
    expect(WarningCode::FilelistMissing, 3, "missing.f")?;
    Ok(())
}
