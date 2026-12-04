//! Append facts in bounded sorted runs, then read immutable key ranges directly from disk.

use crate::{tool_paths::check_cancelled, LintFailure};
use std::fs::{self, File};
use std::io::{self, BufReader, BufWriter, Read, Write};
use std::ops::ControlFlow;
use std::path::PathBuf;
use std::sync::atomic::AtomicBool;
use tempfile::TempDir;

mod disk;
mod saved;
#[cfg(test)]
mod tests;
use disk::{header, offset_at, put, read_at, Positioned};

const RUN_BYTES: usize = 8 * 1024 * 1024;
const MAX_KEY: usize = 64 * 1024;
const MAX_VALUE: usize = 32 * 1024 * 1024;
// Charge the final record and offset. At most one merge generation and its
// incoming runs overlap (under twice that charge).
const DISK_BYTES: u64 = 4 * 1024 * 1024 * 1024;

struct Row {
    key: Box<[u8]>,
    value: Box<[u8]>,
}

pub(in crate::hierarchy) struct SpoolBuilder {
    dir: TempDir,
    runs: Vec<PathBuf>,
    pending: Vec<Row>,
    resident: usize,
    charged: u64,
}

impl SpoolBuilder {
    pub(in crate::hierarchy) fn new() -> io::Result<Self> {
        Ok(Self {
            dir: tempfile::Builder::new().prefix("vedit-trace-").tempdir()?,
            runs: Vec::new(),
            pending: Vec::new(),
            resident: 0,
            charged: 0,
        })
    }

    pub(in crate::hierarchy) fn push(
        &mut self,
        key: &[u8],
        value: &[u8],
        cancel: &AtomicBool,
    ) -> Result<(), LintFailure> {
        check_cancelled(cancel)?;
        if key.len() > MAX_KEY || value.len() > MAX_VALUE {
            return Err(limits(
                "a record exceeds the 64 KiB key or 32 MiB value limit",
            ));
        }
        // Each record has an eight-byte header and an eight-byte disk offset.
        let fields = key.len() + value.len();
        let row_bytes = fields + 16;
        let charge = self.charged + row_bytes as u64;
        if charge > DISK_BYTES {
            return Err(limits("the 4 GiB disk index budget was exceeded"));
        }
        let resident = fields + size_of::<Row>();
        if self.resident + resident > RUN_BYTES && !self.pending.is_empty() {
            self.flush(cancel)?;
        }
        self.charged = charge;
        if resident > RUN_BYTES {
            let mut out = self.new_run().map_err(io_failure)?;
            put(&mut out, key, value).map_err(io_failure)?;
            out.flush().map_err(io_failure)?;
        } else {
            self.resident += resident;
            self.pending.push(Row {
                key: key.into(),
                value: value.into(),
            });
        }
        Ok(())
    }

    fn new_run(&mut self) -> io::Result<BufWriter<File>> {
        let path = self.dir.path().join(format!("run-{}", self.runs.len()));
        let out = File::create(&path)?;
        self.runs.push(path);
        Ok(BufWriter::new(out))
    }

    fn flush(&mut self, cancel: &AtomicBool) -> Result<(), LintFailure> {
        check_cancelled(cancel)?;
        let mut out = self.new_run().map_err(io_failure)?;
        // Stable sort plus ordered run merging preserve append order for duplicate keys.
        self.pending.sort_by(|a, b| a.key.cmp(&b.key));
        for row in self.pending.drain(..) {
            check_cancelled(cancel)?;
            put(&mut out, &row.key, &row.value).map_err(io_failure)?;
        }
        out.flush().map_err(io_failure)?;
        self.resident = 0;
        Ok(())
    }

    pub(in crate::hierarchy) fn finish(
        mut self,
        cancel: &AtomicBool,
    ) -> Result<Spool, LintFailure> {
        check_cancelled(cancel)?;
        if !self.pending.is_empty() {
            self.flush(cancel)?;
        }
        let mut runs = self.runs;
        for pass in 0.. {
            if runs.len() <= disk::FAN_IN {
                break;
            }
            let mut merged = Vec::new();
            for (i, batch) in runs.chunks(disk::FAN_IN).enumerate() {
                let path = self.dir.path().join(format!("merge-{pass}-{i}"));
                let mut out = BufWriter::new(File::create(&path).map_err(io_failure)?);
                disk::merge(batch, &mut out, None, cancel)?;
                out.flush().map_err(io_failure)?;
                remove_runs(batch)?;
                merged.push(path);
            }
            runs = merged;
        }
        // Unnamed files are released with the final handles, even on errors or cancellation.
        let mut data = BufWriter::new(tempfile::tempfile_in(self.dir.path()).map_err(io_failure)?);
        let mut offsets =
            BufWriter::new(tempfile::tempfile_in(self.dir.path()).map_err(io_failure)?);
        let count = disk::merge(&runs, &mut data, Some(&mut offsets), cancel)?;
        let data = data
            .into_inner()
            .map_err(|err| io_failure(err.into_error()))?;
        let offsets = offsets
            .into_inner()
            .map_err(|err| io_failure(err.into_error()))?;
        remove_runs(&runs)?;
        self.dir.close().map_err(io_failure)?;
        check_cancelled(cancel)?;
        Ok(Spool {
            count,
            data,
            offsets,
            data_base: 0,
            offsets_base: 0,
        })
    }
}

fn remove_runs(runs: &[PathBuf]) -> Result<(), LintFailure> {
    for path in runs {
        fs::remove_file(path).map_err(io_failure)?;
    }
    Ok(())
}

pub(in crate::hierarchy) struct Spool {
    count: u64,
    data: File,
    offsets: File,
    data_base: u64,
    offsets_base: u64,
}

impl Spool {
    pub(in crate::hierarchy) fn visit(
        &self,
        key: &[u8],
        mut visit: impl FnMut(&[u8]) -> Result<ControlFlow<()>, LintFailure>,
    ) -> Result<(), LintFailure> {
        self.scan(key, false, |_, value| visit(value))
    }

    pub(in crate::hierarchy) fn visit_prefix(
        &self,
        prefix: &[u8],
        mut visit: impl FnMut(&[u8], &[u8]) -> Result<ControlFlow<()>, LintFailure>,
    ) -> Result<(), LintFailure> {
        self.scan(prefix, true, |key, value| {
            visit(&key[prefix.len()..], value)
        })
    }

    fn scan(
        &self,
        key: &[u8],
        prefix: bool,
        mut visit: impl FnMut(&[u8], &[u8]) -> Result<ControlFlow<()>, LintFailure>,
    ) -> Result<(), LintFailure> {
        let mut scratch = Vec::new();
        let first = self.lower_bound(key, &mut scratch).map_err(io_failure)?;
        if first == self.count {
            return Ok(());
        }
        let offset = self.data_offset(first).map_err(io_failure)?;
        let mut reader = BufReader::new(Positioned {
            file: &self.data,
            offset,
        });
        let mut value = Vec::new();
        for _ in first..self.count {
            let Some(size) = disk::read_key(&mut reader, &mut scratch).map_err(io_failure)? else {
                return Err(io_failure(io::ErrorKind::UnexpectedEof.into()));
            };
            if !(scratch == key || (prefix && scratch.starts_with(key))) {
                break;
            }
            value.resize(size, 0);
            reader.read_exact(&mut value).map_err(io_failure)?;
            if visit(&scratch, &value)?.is_break() {
                break;
            }
        }
        Ok(())
    }

    pub(super) fn contains(&self, key: &[u8]) -> Result<bool, LintFailure> {
        let mut scratch = Vec::new();
        let first = self.lower_bound(key, &mut scratch).map_err(io_failure)?;
        if first == self.count {
            return Ok(false);
        }
        self.read_key_at(first, &mut scratch).map_err(io_failure)?;
        Ok(scratch == key)
    }

    fn data_offset(&self, ordinal: u64) -> io::Result<u64> {
        let offset = offset_at(&self.offsets, self.offsets_base + ordinal * 8)?;
        self.data_base
            .checked_add(offset)
            .ok_or_else(|| io::ErrorKind::InvalidData.into())
    }

    fn read_key_at(&self, ordinal: u64, scratch: &mut Vec<u8>) -> io::Result<()> {
        let offset = self.data_offset(ordinal)?;
        let mut bytes = [0; 8];
        read_at(&self.data, &mut bytes, offset)?;
        let (size, _) = header(bytes)?;
        scratch.resize(size, 0);
        read_at(&self.data, scratch, offset + 8)
    }

    pub(super) fn last_value(&self, key: &[u8]) -> Result<Option<Vec<u8>>, LintFailure> {
        let mut scratch = Vec::new();
        let upper = self.bound(key, &mut scratch, true).map_err(io_failure)?;
        if upper == 0 {
            return Ok(None);
        }
        let offset = self.data_offset(upper - 1).map_err(io_failure)?;
        let mut reader = BufReader::new(Positioned {
            file: &self.data,
            offset,
        });
        let Some(size) = disk::read_key(&mut reader, &mut scratch).map_err(io_failure)? else {
            return Err(io_failure(io::ErrorKind::UnexpectedEof.into()));
        };
        if scratch != key {
            return Ok(None);
        }
        let mut value = vec![0; size];
        reader.read_exact(&mut value).map_err(io_failure)?;
        Ok(Some(value))
    }

    fn lower_bound(&self, key: &[u8], scratch: &mut Vec<u8>) -> io::Result<u64> {
        self.bound(key, scratch, false)
    }

    fn bound(&self, key: &[u8], scratch: &mut Vec<u8>, inclusive: bool) -> io::Result<u64> {
        let mut low = 0;
        let mut high = self.count;
        while low < high {
            let mid = low + (high - low) / 2;
            self.read_key_at(mid, scratch)?;
            let candidate = scratch.as_slice();
            if candidate < key || (inclusive && candidate == key) {
                low = mid + 1;
            } else {
                high = mid;
            }
        }
        Ok(low)
    }
}

pub(super) fn io_failure(error: io::Error) -> LintFailure {
    LintFailure::Io {
        message: format!("signal trace disk index: {error}"),
    }
}

fn limits(message: &str) -> LintFailure {
    LintFailure::Io {
        message: format!("signal trace disk index: {message}"),
    }
}
