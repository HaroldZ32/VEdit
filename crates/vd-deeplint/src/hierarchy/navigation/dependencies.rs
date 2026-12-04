use std::fs::{self, File};
use std::io::{BufRead, BufReader, Read};
use std::path::{Path, PathBuf};
use std::sync::atomic::AtomicBool;
use std::time::SystemTime;

use crate::tool_paths::check_cancelled;
use crate::LintFailure;

const MAX_CACHE_PATHS: usize = 4000;
const MAX_MANIFEST_BYTES: u64 = 4 * 1024 * 1024;

pub(in crate::hierarchy) fn read_dependencies(
    manifest: &Path,
    root: &Path,
    started: SystemTime,
    retain_all: bool,
    cancel: &AtomicBool,
) -> Result<Vec<PathBuf>, LintFailure> {
    let Ok(file) = File::open(manifest) else {
        return Ok(Vec::new());
    };
    let complete = file
        .metadata()
        .is_ok_and(|meta| meta.len() <= MAX_MANIFEST_BYTES);
    let mut cacheable = complete;
    let mut paths = Vec::new();
    let mut reader = BufReader::new(file.take(MAX_MANIFEST_BYTES));
    let mut line = String::new();
    loop {
        check_cancelled(cancel)?;
        line.clear();
        match reader.read_line(&mut line) {
            Ok(0) => break,
            Ok(_) if line.ends_with('\n') => {}
            Ok(_) | Err(_) => return Ok(Vec::new()),
        }
        let dependency = line.trim_end_matches(['\r', '\n']);
        if dependency.is_empty() {
            continue;
        }
        let path = root.join(dependency);
        match fs::metadata(&path).and_then(|metadata| metadata.modified()) {
            Ok(modified) if modified > started && modified <= SystemTime::now() => {
                return Err(LintFailure::TraceInputsChanged);
            }
            Ok(_) => {}
            Err(error) if error.kind() == std::io::ErrorKind::NotFound => {
                return Err(LintFailure::TraceInputsChanged);
            }
            Err(_) => cacheable = false,
        }
        if cacheable && (retain_all || paths.len() < MAX_CACHE_PATHS) {
            paths.push(path);
        } else {
            cacheable = false;
        }
    }
    if !cacheable {
        paths.clear();
    }
    Ok(paths)
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io;
    use std::time::{Duration, UNIX_EPOCH};

    #[test]
    fn missing_or_truncated_manifest_cannot_authorize_reuse() -> io::Result<()> {
        let tempfile = tempfile::tempdir()?;
        let root = tempfile.path();
        let manifest = root.join("deps.txt");
        let source = root.join("local source.sv");
        fs::write(&source, "module test; endmodule\n")?;
        let cancel = AtomicBool::new(false);
        let read = || read_dependencies(&manifest, root, SystemTime::now(), false, &cancel);
        assert!(matches!(read(), Ok(paths) if paths.is_empty()));
        fs::write(&manifest, "local source.sv")?;
        assert!(matches!(read(), Ok(paths) if paths.is_empty()));
        fs::write(&manifest, "local source.sv\n")?;
        assert!(matches!(read(), Ok(paths) if paths == [source]));
        File::options()
            .write(true)
            .open(&manifest)?
            .set_len(MAX_MANIFEST_BYTES + 1)?;
        assert!(matches!(read(), Ok(paths) if paths.is_empty()));
        Ok(())
    }

    #[test]
    fn a_listed_include_edited_past_the_cache_budget_invalidates_the_trace() -> io::Result<()> {
        let tempfile = tempfile::tempdir()?;
        let root = tempfile.path();
        let original = root.join("original.sv");
        let include = root.join("changed.svh");
        fs::write(&original, "module test; endmodule\n")?;
        let started = UNIX_EPOCH + Duration::from_secs(1000);
        let edited = started + Duration::from_secs(1);
        File::options()
            .write(true)
            .open(&original)?
            .set_modified(started)?;
        fs::write(&include, "// changed after compilation\n")?;
        File::options()
            .write(true)
            .open(&include)?
            .set_modified(edited)?;
        let manifest = root.join("deps.txt");
        fs::write(
            &manifest,
            "original.sv\n".repeat(MAX_CACHE_PATHS) + "changed.svh\n",
        )?;
        let cancel = AtomicBool::new(false);
        let read = |since| read_dependencies(&manifest, root, since, false, &cancel);
        assert!(matches!(read(edited), Ok(paths) if paths.is_empty()));
        assert!(
            matches!(read_dependencies(&manifest, root, edited, true, &cancel),
            Ok(paths) if paths.len() == MAX_CACHE_PATHS + 1 && paths.last() == Some(&include))
        );
        assert!(matches!(
            read(started),
            Err(LintFailure::TraceInputsChanged)
        ));
        Ok(())
    }
}
