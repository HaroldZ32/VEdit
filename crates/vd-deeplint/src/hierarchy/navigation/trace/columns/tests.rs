use super::*;
use crate::tool_paths::Columns;
use std::io::Write;

fn message(error: LintFailure) -> io::Error {
    io::Error::other(error.user_message())
}

#[test]
fn ten_million_blank_lines_keep_exact_utf16_tail() -> io::Result<()> {
    const LINES: u32 = 10_000_000;
    let dir = tempfile::tempdir()?;
    let path = dir.path().join("generated.sv");
    let mut file = File::create(&path)?;
    let chunk = [b'\n'; 10_000];
    for _ in 0..LINES / 10_000 {
        file.write_all(&chunk)?;
    }
    file.write_all("a🧪中z\r\n".as_bytes())?;
    drop(file);
    let cancel = AtomicBool::new(false);
    let mut columns = TraceColumns::new().map_err(message)?;
    for (line, byte, expected) in [
        (LINES, 3, 1),
        (LINES, 5, 3),
        (LINES, 8, 4),
        (LINES, 100, 5),
        (LINES - 1, 100, 0),
        (0, 100, 0),
        (LINES + 1, 100, 0),
        (LINES + 2, 100, 100),
    ] {
        assert_eq!(
            columns
                .char_column(&path, line, byte, &cancel)
                .map_err(message)?,
            expected
        );
    }
    assert_eq!(columns.line_bytes, (u64::from(LINES) + 2) * 8);
    assert!(columns.checkpoint_bytes < 4096);
    assert_eq!(columns.files.len(), 1);
    Ok(())
}

#[test]
fn long_unicode_positions_match_existing_boundary_semantics() -> io::Result<()> {
    let dir = tempfile::tempdir()?;
    let path = dir.path().join("unicode.sv");
    let padding = CHUNK - 1;
    let text = format!(
        "\n{}🧪{}中z\r\n\n\r",
        " ".repeat(padding - 1),
        "b".repeat(CHUNK)
    );
    std::fs::write(&path, text)?;
    let cancel = AtomicBool::new(false);
    let mut existing = Columns::new();
    let mut columns = TraceColumns::new().map_err(message)?;
    for line in [1, 0, 2, 3, 4] {
        let pad = u32::try_from(padding).map_err(io::Error::other)?;
        for byte in [0, pad - 1, pad, pad + 1, pad + 2, pad + 3, pad + 4, 200_000] {
            assert_eq!(
                columns
                    .char_column(&path, line, byte, &cancel)
                    .map_err(message)?,
                existing.char_column(&path, line, byte),
                "line {line}, byte {byte}"
            );
        }
    }
    cancel.store(true, std::sync::atomic::Ordering::SeqCst);
    assert!(matches!(
        columns.char_column(&path, 1, 1, &cancel),
        Err(LintFailure::Cancelled)
    ));
    Ok(())
}

#[test]
fn missing_and_invalid_sources_keep_the_compiler_byte_column() -> io::Result<()> {
    let dir = tempfile::tempdir()?;
    let path = dir.path().join("invalid.sv");
    let mut file = File::create(&path)?;
    file.write_all(&[b'\n'; CHUNK])?;
    file.write_all(b"incomplete \xf0\x9f")?;
    drop(file);
    let cancel = AtomicBool::new(false);
    let mut columns = TraceColumns::new().map_err(message)?;
    for source in [&path, dir.path(), &dir.path().join("missing.sv")] {
        assert_eq!(
            columns
                .char_column(source, 0, 90, &cancel)
                .map_err(message)?,
            90
        );
    }
    assert_eq!(columns.lines.metadata()?.len(), 0);
    assert_eq!(columns.checkpoints.metadata()?.len(), 0);
    Ok(())
}
