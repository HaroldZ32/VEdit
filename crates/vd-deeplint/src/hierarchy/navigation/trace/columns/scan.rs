use super::{index_failure, ASCII, CHUNK, CR, OFFSET};
use crate::{tool_paths::check_cancelled, LintFailure};
use std::fs::File;
use std::io::{self, BufWriter, Read, Write};
use std::sync::atomic::AtomicBool;

#[derive(Default)]
pub(super) struct Counts {
    pub(super) lines: u64,
    pub(super) checkpoints: u64,
}

struct Scan<'a> {
    lines: BufWriter<&'a mut File>,
    checkpoints: BufWriter<&'a mut File>,
    counts: Counts,
    remaining: u64,
    byte: u64,
    units: u64,
    last: Option<u8>,
    ascii: bool,
}

impl Scan<'_> {
    fn text(&mut self, text: &str) -> Result<(), LintFailure> {
        for segment in text.as_bytes().split_inclusive(|&byte| byte == b'\n') {
            let body = segment.strip_suffix(b"\n").unwrap_or(segment);
            if self.ascii && !body.is_ascii() {
                self.ascii = false;
            }
            self.last = body.last().copied().or(self.last);
            self.byte += body.len() as u64;
            if body.len() != segment.len() {
                self.line()?;
                self.byte += 1;
            }
        }
        self.units += if text.is_ascii() {
            text.len()
        } else {
            text.encode_utf16().count()
        } as u64;
        Ok(())
    }

    fn line(&mut self) -> Result<(), LintFailure> {
        self.charge(8)?;
        if self.byte > OFFSET {
            return Err(index_failure("source offset exceeded the supported range"));
        }
        let marker = self.byte
            | (if self.ascii { ASCII } else { 0 })
            | (if self.last == Some(b'\r') { CR } else { 0 });
        self.lines
            .write_all(&marker.to_le_bytes())
            .map_err(index_failure)?;
        self.counts.lines += 8;
        self.last = None;
        self.ascii = true;
        Ok(())
    }

    fn checkpoint(&mut self) -> Result<(), LintFailure> {
        self.charge(16)?;
        self.checkpoints
            .write_all(&self.byte.to_le_bytes())
            .map_err(index_failure)?;
        self.checkpoints
            .write_all(&self.units.to_le_bytes())
            .map_err(index_failure)?;
        self.counts.checkpoints += 16;
        Ok(())
    }

    fn charge(&mut self, bytes: u64) -> Result<(), LintFailure> {
        self.remaining = self
            .remaining
            .checked_sub(bytes)
            .ok_or_else(|| index_failure("scratch index disk budget exceeded (1 GiB)"))?;
        Ok(())
    }
}

pub(super) fn utf8_prefix(input: &[u8]) -> Option<(&str, usize)> {
    match std::str::from_utf8(input) {
        Ok(text) => Some((text, 0)),
        Err(error) if error.error_len().is_none() => {
            let valid = error.valid_up_to();
            std::str::from_utf8(&input[..valid])
                .ok()
                .map(|text| (text, input.len() - valid))
        }
        Err(_) => None,
    }
}

pub(super) fn index(
    mut file: File,
    lines: &mut File,
    checkpoints: &mut File,
    remaining: u64,
    cancel: &AtomicBool,
) -> Result<Option<Counts>, LintFailure> {
    let mut scan = Scan {
        lines: BufWriter::with_capacity(CHUNK, lines),
        checkpoints: BufWriter::new(checkpoints),
        counts: Counts::default(),
        remaining,
        byte: 0,
        units: 0,
        last: None,
        ascii: true,
    };
    scan.checkpoint()?;
    let mut buffer = [0_u8; CHUNK + 3];
    let mut carry = 0;
    loop {
        check_cancelled(cancel)?;
        let Ok(read) = fill(&mut file, &mut buffer[carry..carry + CHUNK]) else {
            return Ok(None);
        };
        let bytes = carry + read;
        let Some((text, rest)) = utf8_prefix(&buffer[..bytes]) else {
            return Ok(None);
        };
        if read < CHUNK && rest != 0 {
            return Ok(None);
        }
        scan.text(text)?;
        if read < CHUNK {
            break;
        }
        scan.checkpoint()?;
        buffer.copy_within(bytes - rest..bytes, 0);
        carry = rest;
    }
    check_cancelled(cancel)?;
    scan.line()?;
    scan.lines.flush().map_err(index_failure)?;
    scan.checkpoints.flush().map_err(index_failure)?;
    Ok(Some(scan.counts))
}

fn fill(file: &mut File, mut buffer: &mut [u8]) -> io::Result<usize> {
    let size = buffer.len();
    while !buffer.is_empty() {
        match file.read(buffer) {
            Ok(0) => break,
            Ok(n) => buffer = &mut buffer[n..],
            Err(error) if error.kind() == io::ErrorKind::Interrupted => {}
            Err(error) => return Err(error),
        }
    }
    Ok(size - buffer.len())
}
