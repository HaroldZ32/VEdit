use core::{ffi::CStr, str::Utf8Error};

use crate::raw::RawEvent;

/// An event delivered by VEdit to an active plugin.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[non_exhaustive]
pub enum EventKind {
    Command,
    Control,
    ProjectChanged,
    ActiveFileChanged,
    DocumentSaved,
    ProcessExited,
    Unknown(u32),
}

impl From<u32> for EventKind {
    fn from(kind: u32) -> Self {
        match kind {
            1 => Self::Command,
            2 => Self::Control,
            3 => Self::ProjectChanged,
            4 => Self::ActiveFileChanged,
            5 => Self::DocumentSaved,
            6 => Self::ProcessExited,
            kind => Self::Unknown(kind),
        }
    }
}

/// Borrowed UTF-8 event data, valid for the current callback.
#[derive(Clone, Copy, Debug)]
#[non_exhaustive]
pub struct Event<'a> {
    pub kind: EventKind,
    pub id: &'a str,
    pub panel_id: &'a str,
    pub text: &'a str,
    pub project_root: &'a str,
    pub active_file: &'a str,
    pub status: i32,
}

impl<'a> Event<'a> {
    /// The host must lend each non-null string through the callback.
    pub(crate) unsafe fn from_raw(raw: &'a RawEvent) -> Result<Self, Utf8Error> {
        let text = |pointer: *const core::ffi::c_char| {
            if pointer.is_null() {
                return Ok("");
            }
            // SAFETY: each non-null pointer leads to a host-owned NUL-terminated string.
            unsafe { CStr::from_ptr(pointer) }.to_str()
        };
        Ok(Self {
            kind: raw.kind.into(),
            id: text(raw.id)?,
            panel_id: text(raw.panel_id)?,
            text: text(raw.text)?,
            project_root: text(raw.project_root)?,
            active_file: text(raw.active_file)?,
            status: raw.status,
        })
    }
}
