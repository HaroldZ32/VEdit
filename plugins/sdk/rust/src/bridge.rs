use core::{
    ffi::{CStr, c_char, c_void},
    ptr,
};
use std::{
    ffi::CString,
    panic::{AssertUnwindSafe, catch_unwind},
};

use crate::{
    Event, Host, Plugin,
    raw::{
        ABI_VERSION, AddQtPanel, ERROR, Header, OK, QT_PANEL_SIZE, RESOURCES_SIZE, RawEvent,
        RawHost, RawHostWithQt, RawHostWithResources, VisitResources, struct_size,
    },
};

/// Opaque to Rust authors. Its layout mirrors `VeditPluginV1` in the C header.
#[repr(C)]
pub struct Descriptor {
    abi_version: u32,
    struct_size: u32,
    id: *const c_char,
    start: unsafe extern "C" fn(*const RawHost, *const c_char, *mut *mut c_void) -> i32,
    event: unsafe extern "C" fn(*mut c_void, *const RawEvent),
    stop: unsafe extern "C" fn(*mut c_void),
}

// SAFETY: the descriptor stores only immutable fields and points at a static C string.
unsafe impl Sync for Descriptor {}

impl Descriptor {
    /// Used by `export_plugin!` to assemble a static descriptor.
    pub const fn of<P: Plugin>(id: &'static CStr) -> Self {
        Self {
            abi_version: ABI_VERSION,
            struct_size: struct_size::<Self>(),
            id: id.as_ptr(),
            start: start::<P>,
            event: event::<P>,
            stop: stop::<P>,
        }
    }
}

struct Instance<P> {
    host: RawHost,
    add_qt_panel: Option<AddQtPanel>,
    visit_resources: Option<VisitResources>,
    plugin: P,
}

fn report(host: &Host<'_>, message: &str) {
    let payload = CString::new(format!("VEdit plugin: {message}\n"));
    let text = payload
        .as_deref()
        .unwrap_or(c"VEdit plugin callback failed\n");
    if let Err(error) = host.write_output(text) {
        eprintln!("VEdit plugin could not report a callback failure: {error}");
    }
}

unsafe extern "C" fn start<P: Plugin>(
    host: *const RawHost,
    plugin_root: *const c_char,
    state: *mut *mut c_void,
) -> i32 {
    if state.is_null() || plugin_root.is_null() {
        return ERROR;
    }
    // SAFETY: the ABI caller provides writable storage for one output pointer.
    unsafe { state.write(ptr::null_mut()) };
    // SAFETY: any non-null table starts with this initialized common prefix.
    let Some(header) = (unsafe { host.cast::<Header>().as_ref() }) else {
        return ERROR;
    };
    if header.abi_version != ABI_VERSION || header.struct_size < struct_size::<RawHost>() {
        return ERROR;
    }
    let add_qt_panel = if header.struct_size >= QT_PANEL_SIZE {
        let extended = host.cast::<RawHostWithQt>();
        // SAFETY: the advertised size covers this initialized optional function pointer.
        unsafe { (&raw const (*extended).add_qt_panel).read() }
    } else {
        None
    };
    let visit_resources = if header.struct_size >= RESOURCES_SIZE {
        let extended = host.cast::<RawHostWithResources>();
        // SAFETY: the advertised size covers this initialized optional function pointer.
        unsafe { (&raw const (*extended).visit_resources).read() }
    } else {
        None
    };
    // SAFETY: the accepted size covers the initialized v1 core table and its alignment.
    let host = unsafe { host.read() };
    // SAFETY: the host lends the NUL-terminated plugin path until start returns.
    let plugin_root = unsafe { CStr::from_ptr(plugin_root) };
    let services = Host(&host, add_qt_panel, visit_resources);
    let started = catch_unwind(AssertUnwindSafe(|| {
        match P::start(&services, plugin_root) {
            Ok(plugin) => Some(Box::new(Instance {
                host,
                add_qt_panel,
                visit_resources,
                plugin,
            })),
            Err(error) => {
                report(&services, &error.to_string());
                None
            }
        }
    }));
    match started {
        Ok(Some(instance)) => {
            // SAFETY: the caller's output slot owns this new allocation until stop.
            unsafe { state.write(Box::into_raw(instance).cast()) };
            OK
        }
        Ok(None) | Err(_) => ERROR,
    }
}

unsafe extern "C" fn event<P: Plugin>(state: *mut c_void, raw_event: *const RawEvent) {
    // SAFETY: any non-null event starts with an initialized u32 size field.
    let Some(size) = (unsafe { raw_event.cast::<u32>().as_ref() }) else {
        return;
    };
    if *size < struct_size::<RawEvent>() {
        return;
    }
    // SAFETY: the accepted size covers an initialized and suitably aligned v1 event.
    let raw_event = unsafe { &*raw_event };
    // SAFETY: the host lends the event and all of its strings until this callback returns.
    let Ok(event) = (unsafe { Event::from_raw(raw_event) }) else {
        return;
    };
    // SAFETY: the host serializes callbacks and returns the allocation from start.
    let Some(instance) = (unsafe { state.cast::<Instance<P>>().as_mut() }) else {
        return;
    };
    let services = Host(
        &instance.host,
        instance.add_qt_panel,
        instance.visit_resources,
    );
    if catch_unwind(AssertUnwindSafe(|| {
        if let Err(error) = instance.plugin.event(&services, event) {
            report(&services, &error.to_string());
        }
    }))
    .is_err()
    {
        eprintln!("VEdit plugin panicked in an event callback");
    }
}

unsafe extern "C" fn stop<P: Plugin>(state: *mut c_void) {
    if state.is_null() {
        return;
    }
    // SAFETY: the host stops each successful instance once after all its event callbacks.
    let instance = unsafe { Box::from_raw(state.cast::<Instance<P>>()) };
    if catch_unwind(AssertUnwindSafe(|| {
        instance.plugin.stop(&Host(
            &instance.host,
            instance.add_qt_panel,
            instance.visit_resources,
        ))
    }))
    .is_err()
    {
        eprintln!("VEdit plugin panicked in its stop callback");
    }
}

#[cfg(test)]
mod tests;
