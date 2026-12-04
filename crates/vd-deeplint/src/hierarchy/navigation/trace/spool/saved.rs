use super::{disk::Positioned, io_failure, Spool, DISK_BYTES};
use crate::{tool_paths::check_cancelled, LintFailure};
use std::fs::{self, File};
use std::io::{self, BufReader, BufWriter, Read, Write};
use std::path::Path;
use std::sync::atomic::AtomicBool;

// Bump the magic whenever the saved layout or the trace fact representation changes.
const MAGIC: &[u8; 8] = b"VDTRACE2";
const HEADER_BYTES: u64 = 32;
const MAX_METADATA_BYTES: u64 = 32 * 1024 * 1024;
const CHECKSUM_SEED: u64 = 0xcbf2_9ce4_8422_2325;
const CHECKSUM_PRIME: u64 = 0x0100_0000_01b3;

struct Layout {
    metadata: u64,
    data: u64,
    count: u64,
}

impl Layout {
    fn new(metadata: u64, data: u64, count: u64) -> io::Result<Self> {
        if metadata > MAX_METADATA_BYTES
            || data > DISK_BYTES
            || count > (DISK_BYTES - data) / 8
            || count > data / 8
            || (count == 0) != (data == 0)
        {
            return Err(io::ErrorKind::InvalidData.into());
        }
        Ok(Self {
            metadata,
            data,
            count,
        })
    }

    fn open_spool(&self, file: File) -> io::Result<Spool> {
        Ok(Spool {
            count: self.count,
            offsets: file.try_clone()?,
            data: file,
            data_base: HEADER_BYTES + self.metadata,
            offsets_base: HEADER_BYTES + self.metadata + self.data,
        })
    }
}

struct Checksum(u64);

impl Checksum {
    fn new(header: &[u8], metadata: &[u8]) -> Self {
        let mut hash = Self(CHECKSUM_SEED);
        hash.update(header);
        hash.update(metadata);
        hash
    }

    fn update(&mut self, bytes: &[u8]) {
        for &byte in bytes {
            self.0 = (self.0 ^ u64::from(byte)).wrapping_mul(CHECKSUM_PRIME);
        }
    }

    fn transfer(
        &mut self,
        input: &mut impl Read,
        output: &mut impl Write,
        mut remaining: u64,
        cancel: &AtomicBool,
    ) -> Result<(), LintFailure> {
        let mut buffer = [0; 64 * 1024];
        while remaining > 0 {
            check_cancelled(cancel)?;
            let bytes = remaining.min(buffer.len() as u64) as usize;
            let chunk = &mut buffer[..bytes];
            input.read_exact(chunk).map_err(io_failure)?;
            self.update(chunk);
            output.write_all(chunk).map_err(io_failure)?;
            remaining -= bytes as u64;
        }
        Ok(())
    }
}

fn header_field(bytes: &[u8]) -> io::Result<u64> {
    Ok(u64::from_le_bytes(
        bytes.try_into().map_err(io::Error::other)?,
    ))
}

impl Spool {
    pub(in crate::hierarchy::navigation::trace) fn open_saved(
        path: &Path,
        cancel: &AtomicBool,
    ) -> Result<(Self, Vec<u8>), LintFailure> {
        let open = || -> io::Result<_> {
            if !path.symlink_metadata()?.is_file() {
                return Err(io::ErrorKind::InvalidData.into());
            }
            let file = File::open(path)?;
            let mut input = BufReader::new(file);
            let mut header = [0; HEADER_BYTES as usize];
            input.read_exact(&mut header)?;
            if &header[..8] != MAGIC {
                return Err(io::ErrorKind::InvalidData.into());
            }
            let layout = Layout::new(
                header_field(&header[8..16])?,
                header_field(&header[16..24])?,
                header_field(&header[24..32])?,
            )?;
            let payload = layout.data + layout.count * 8;
            let length = HEADER_BYTES + layout.metadata + payload + 8;
            if input.get_ref().metadata()?.len() != length {
                return Err(io::ErrorKind::InvalidData.into());
            }
            let mut metadata = vec![0; layout.metadata as usize];
            input.read_exact(&mut metadata)?;
            Ok((input, layout, header, metadata, payload))
        };
        check_cancelled(cancel)?;
        let (mut input, layout, header, metadata, payload) = open().map_err(io_failure)?;
        let mut checksum = Checksum::new(&header, &metadata);
        checksum.transfer(&mut input, &mut io::sink(), payload, cancel)?;
        let mut expected = [0; 8];
        input.read_exact(&mut expected).map_err(io_failure)?;
        if checksum.0 != u64::from_le_bytes(expected) {
            return Err(io_failure(io::ErrorKind::InvalidData.into()));
        }
        let store = layout.open_spool(input.into_inner()).map_err(io_failure)?;
        Ok((store, metadata))
    }

    pub(in crate::hierarchy::navigation::trace) fn save(
        &self,
        path: &Path,
        metadata: &[u8],
        cancel: &AtomicBool,
        validate: impl FnOnce() -> Result<(), LintFailure>,
    ) -> Result<Self, LintFailure> {
        check_cancelled(cancel)?;
        let parent = path
            .parent()
            .ok_or_else(|| io_failure(io::ErrorKind::InvalidInput.into()))?;
        let data = if self.offsets_base == 0 {
            self.data.metadata().map_err(io_failure)?.len()
        } else {
            self.offsets_base - self.data_base
        };
        let layout = Layout::new(metadata.len() as u64, data, self.count).map_err(io_failure)?;
        fs::create_dir_all(parent).map_err(io_failure)?;
        let temp = tempfile::Builder::new()
            .prefix(".trace-")
            .tempfile_in(parent)
            .map_err(io_failure)?;
        let mut header = [0; HEADER_BYTES as usize];
        header[..8].copy_from_slice(MAGIC);
        header[8..16].copy_from_slice(&layout.metadata.to_le_bytes());
        header[16..24].copy_from_slice(&layout.data.to_le_bytes());
        header[24..32].copy_from_slice(&layout.count.to_le_bytes());
        let mut out = BufWriter::new(temp.as_file());
        out.write_all(&header).map_err(io_failure)?;
        out.write_all(metadata).map_err(io_failure)?;
        let mut checksum = Checksum::new(&header, metadata);
        checksum.transfer(
            &mut Positioned {
                file: &self.data,
                offset: self.data_base,
            },
            &mut out,
            layout.data,
            cancel,
        )?;
        checksum.transfer(
            &mut Positioned {
                file: &self.offsets,
                offset: self.offsets_base,
            },
            &mut out,
            layout.count * 8,
            cancel,
        )?;
        out.write_all(&checksum.0.to_le_bytes())
            .map_err(io_failure)?;
        out.into_inner()
            .map_err(|error| io_failure(error.into_error()))?;
        temp.as_file().sync_all().map_err(io_failure)?;
        let store = layout
            .open_spool(File::open(temp.path()).map_err(io_failure)?)
            .map_err(io_failure)?;
        validate()?;
        check_cancelled(cancel)?;
        temp.persist(path)
            .map_err(|error| io_failure(error.error))?;
        Ok(store)
    }
}
