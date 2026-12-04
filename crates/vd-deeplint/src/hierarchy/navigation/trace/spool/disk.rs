use super::{io_failure, MAX_KEY, MAX_VALUE};
use crate::{tool_paths::check_cancelled, LintFailure};
use std::cmp::Reverse;
use std::collections::BinaryHeap;
use std::fs::File;
use std::io::{self, BufReader, Read, Write};
use std::path::PathBuf;
use std::sync::atomic::AtomicBool;

pub(super) const FAN_IN: usize = 16;

pub(super) fn header(bytes: [u8; 8]) -> io::Result<(usize, usize)> {
    let (key, value) = bytes.split_at(4);
    let key = u32::from_le_bytes(key.try_into().map_err(io::Error::other)?) as usize;
    let value = u32::from_le_bytes(value.try_into().map_err(io::Error::other)?) as usize;
    if key > MAX_KEY || value > MAX_VALUE {
        return Err(io::ErrorKind::InvalidData.into());
    }
    Ok((key, value))
}

pub(super) fn read_key(reader: &mut impl Read, key: &mut Vec<u8>) -> io::Result<Option<usize>> {
    let mut bytes = [0; 8];
    match reader.read(&mut bytes[..1])? {
        0 => return Ok(None),
        _ => reader.read_exact(&mut bytes[1..])?,
    }
    let (key_size, value_size) = header(bytes)?;
    key.resize(key_size, 0);
    reader.read_exact(key)?;
    Ok(Some(value_size))
}

pub(super) fn write_header(out: &mut impl Write, key: &[u8], value_size: usize) -> io::Result<()> {
    out.write_all(
        &u32::try_from(key.len())
            .map_err(io::Error::other)?
            .to_le_bytes(),
    )?;
    out.write_all(
        &u32::try_from(value_size)
            .map_err(io::Error::other)?
            .to_le_bytes(),
    )?;
    out.write_all(key)
}

pub(super) fn put(out: &mut impl Write, key: &[u8], value: &[u8]) -> io::Result<()> {
    write_header(out, key, value.len())?;
    out.write_all(value)
}

pub(super) fn merge(
    paths: &[PathBuf],
    out: &mut impl Write,
    mut offsets: Option<&mut dyn Write>,
    cancel: &AtomicBool,
) -> Result<u64, LintFailure> {
    let mut readers = paths
        .iter()
        .map(File::open)
        .map(|file| file.map(BufReader::new))
        .collect::<io::Result<Vec<_>>>()
        .map_err(io_failure)?;
    let mut heap = BinaryHeap::new();
    for (slot, reader) in readers.iter_mut().enumerate() {
        let mut key = Vec::new();
        if let Some(size) = read_key(reader, &mut key).map_err(io_failure)? {
            heap.push(Reverse((key, slot, size)));
        }
    }
    let mut offset = 0_u64;
    let mut count = 0;
    while let Some(Reverse((mut key, slot, size))) = heap.pop() {
        check_cancelled(cancel)?;
        if let Some(index) = &mut offsets {
            index.write_all(&offset.to_le_bytes()).map_err(io_failure)?;
        }
        write_header(out, &key, size).map_err(io_failure)?;
        let reader = &mut readers[slot];
        let copied = io::copy(&mut (&mut *reader).take(size as u64), out).map_err(io_failure)?;
        if copied != size as u64 {
            return Err(io_failure(io::ErrorKind::UnexpectedEof.into()));
        }
        offset += 8 + key.len() as u64 + copied;
        count += 1;
        if let Some(size) = read_key(reader, &mut key).map_err(io_failure)? {
            heap.push(Reverse((key, slot, size)));
        }
    }
    Ok(count)
}

pub(super) fn offset_at(index: &File, byte_offset: u64) -> io::Result<u64> {
    let mut bytes = [0; 8];
    read_at(index, &mut bytes, byte_offset)?;
    Ok(u64::from_le_bytes(bytes))
}

pub(super) fn read_at(file: &File, buffer: &mut [u8], offset: u64) -> io::Result<()> {
    Positioned { file, offset }.read_exact(buffer)
}

pub(super) struct Positioned<'a> {
    pub(super) file: &'a File,
    pub(super) offset: u64,
}

impl Read for Positioned<'_> {
    fn read(&mut self, buffer: &mut [u8]) -> io::Result<usize> {
        #[cfg(unix)]
        let read = std::os::unix::fs::FileExt::read_at(self.file, buffer, self.offset)?;
        #[cfg(windows)]
        let read = std::os::windows::fs::FileExt::seek_read(self.file, buffer, self.offset)?;
        self.offset += read as u64;
        Ok(read)
    }
}
