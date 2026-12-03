//! Trace-only UTF-16 conversion. Line and character offsets stay in builder scratch files.

use crate::{tool_paths::check_cancelled, LintFailure};
use std::collections::HashMap;
use std::fs::File;
use std::io::{self, Read, Seek, SeekFrom};
use std::path::{Path, PathBuf};
use std::sync::atomic::AtomicBool;

mod scan;
#[cfg(test)]
mod tests;

const CHUNK: usize = 64 * 1024;
const CHUNK_BYTES: u64 = CHUNK as u64;
const ASCII: u64 = 1 << 63;
const CR: u64 = 1 << 62;
const OFFSET: u64 = CR - 1;
const PATH_BUDGET: usize = 4 * 1024 * 1024;
const DISK_BUDGET: u64 = 1024 * 1024 * 1024;

#[derive(Clone, Copy)]
struct Source {
    line_base: u64,
    line_count: u64,
    checkpoints: u64,
}

pub(super) struct TraceColumns {
    lines: File,
    checkpoints: File,
    files: HashMap<PathBuf, Option<Source>>,
    path_charge: usize,
    line_bytes: u64,
    checkpoint_bytes: u64,
}

impl TraceColumns {
    pub(super) fn new() -> Result<Self, LintFailure> {
        Ok(Self {
            lines: tempfile::tempfile().map_err(index_failure)?,
            checkpoints: tempfile::tempfile().map_err(index_failure)?,
            files: HashMap::new(),
            path_charge: 0,
            line_bytes: 0,
            checkpoint_bytes: 0,
        })
    }

    pub(super) fn char_column(
        &mut self,
        path: &Path,
        line: u32,
        byte: u32,
        cancel: &AtomicBool,
    ) -> Result<u32, LintFailure> {
        check_cancelled(cancel)?;
        let source = self.source(path, cancel)?;
        let Some(source) = source.filter(|source| u64::from(line) < source.line_count) else {
            return Ok(byte);
        };
        let row = source.line_base + u64::from(line) * 8;
        let (start, marker) = self.line_markers(row, line).map_err(index_failure)?;
        let end = (marker & OFFSET) - u64::from(marker & CR != 0);
        let width = (end - start).min(u64::from(byte));
        if marker & ASCII != 0 || width == 0 {
            return Ok(u32::try_from(width).unwrap_or(byte));
        }
        let Some(mut file) = regular_file(path) else {
            return Ok(byte);
        };
        let converted = if width <= CHUNK_BYTES {
            utf16_prefix(&mut file, start, width, cancel)?
        } else {
            let before = self.utf16_at(source, &mut file, start, cancel)?;
            let after = self.utf16_at(source, &mut file, start + width, cancel)?;
            before.zip(after).and_then(|(a, b)| b.checked_sub(a))
        };
        Ok(converted
            .and_then(|units| u32::try_from(units).ok())
            .unwrap_or(byte))
    }

    fn line_markers(&mut self, row: u64, line: u32) -> io::Result<(u64, u64)> {
        if line == 0 {
            return Ok((0, u64::from_le_bytes(read_at(&mut self.lines, row)?)));
        }
        let (previous, current) = words(read_at::<16>(&mut self.lines, row - 8)?);
        Ok(((previous & OFFSET) + 1, current))
    }

    fn utf16_at(
        &mut self,
        source: Source,
        file: &mut File,
        byte: u64,
        cancel: &AtomicBool,
    ) -> Result<Option<u64>, LintFailure> {
        let checkpoint = source.checkpoints + (byte / CHUNK_BYTES) * 16;
        let (offset, before) =
            words(read_at::<16>(&mut self.checkpoints, checkpoint).map_err(index_failure)?);
        Ok(utf16_prefix(file, offset, byte - offset, cancel)?.map(|width| before + width))
    }

    fn source(&mut self, path: &Path, cancel: &AtomicBool) -> Result<Option<Source>, LintFailure> {
        if let Some(source) = self.files.get(path) {
            return Ok(*source);
        }
        // Charge even missing paths and include room for HashMap entry overhead.
        let charge = self
            .path_charge
            .saturating_add(path.as_os_str().len())
            .saturating_add(128);
        if charge > PATH_BUDGET {
            return Err(index_failure("source path budget exceeded (4 MiB)"));
        }
        let source = match regular_file(path) {
            Some(file) => self.index_file(file, cancel)?,
            None => None,
        };
        self.path_charge = charge;
        self.files.insert(path.to_path_buf(), source);
        Ok(source)
    }

    fn index_file(
        &mut self,
        file: File,
        cancel: &AtomicBool,
    ) -> Result<Option<Source>, LintFailure> {
        self.lines
            .seek(SeekFrom::Start(self.line_bytes))
            .map_err(index_failure)?;
        self.checkpoints
            .seek(SeekFrom::Start(self.checkpoint_bytes))
            .map_err(index_failure)?;
        let Some(counts) = scan::index(
            file,
            &mut self.lines,
            &mut self.checkpoints,
            DISK_BUDGET - self.line_bytes - self.checkpoint_bytes,
            cancel,
        )?
        else {
            self.lines.set_len(self.line_bytes).map_err(index_failure)?;
            self.checkpoints
                .set_len(self.checkpoint_bytes)
                .map_err(index_failure)?;
            return Ok(None);
        };
        let result = Source {
            line_base: self.line_bytes,
            line_count: counts.lines / 8,
            checkpoints: self.checkpoint_bytes,
        };
        self.line_bytes += counts.lines;
        self.checkpoint_bytes += counts.checkpoints;
        Ok(Some(result))
    }
}

fn regular_file(path: &Path) -> Option<File> {
    if !path.metadata().is_ok_and(|metadata| metadata.is_file()) {
        return None;
    }
    File::open(path).ok()
}

fn read_at<const N: usize>(file: &mut File, offset: u64) -> io::Result<[u8; N]> {
    let mut buffer = [0; N];
    file.seek(SeekFrom::Start(offset))?;
    file.read_exact(&mut buffer)?;
    Ok(buffer)
}

fn words(bytes: [u8; 16]) -> (u64, u64) {
    let (first, second) = bytes.split_at(8);
    let mut low = [0; 8];
    let mut high = [0; 8];
    low.copy_from_slice(first);
    high.copy_from_slice(second);
    (u64::from_le_bytes(low), u64::from_le_bytes(high))
}

fn utf16_prefix(
    file: &mut File,
    start: u64,
    width: u64,
    cancel: &AtomicBool,
) -> Result<Option<u64>, LintFailure> {
    check_cancelled(cancel)?;
    let Ok(size) = usize::try_from(width) else {
        return Ok(None);
    };
    let mut buffer = [0_u8; CHUNK + 3];
    let Some(input) = buffer.get_mut(..size) else {
        return Ok(None);
    };
    if file
        .seek(SeekFrom::Start(start))
        .and_then(|_| file.read_exact(input))
        .is_err()
    {
        return Ok(None);
    }
    let Some((text, _)) = scan::utf8_prefix(input) else {
        return Ok(None);
    };
    Ok(Some(text.encode_utf16().count() as u64))
}

fn index_failure(error: impl std::fmt::Display) -> LintFailure {
    LintFailure::Io {
        message: format!("signal trace source positions: {error}"),
    }
}
