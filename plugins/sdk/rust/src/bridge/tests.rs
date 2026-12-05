use core::ffi::c_void;

use super::*;
use crate::{EventKind, PluginResult, Process, QtWidgetFactory, raw::RawProcess};

mod resources;

#[derive(Default)]
struct Calls {
    started: bool,
    event: bool,
    process: bool,
    stopped: bool,
    registered_qt_panels: usize,
}

struct TestPlugin;

impl Plugin for TestPlugin {
    fn start(host: &Host<'_>, root: &CStr) -> PluginResult<Self> {
        if root == c"/plugins/probe" {
            host.write_output(c"start")?;
        }
        Ok(Self)
    }

    fn event(&mut self, host: &Host<'_>, event: Event<'_>) -> PluginResult<()> {
        if event.kind == EventKind::Command && event.id == "run" && event.project_root == "/project"
        {
            host.write_output(c"event")?;
            host.start_process(&Process {
                program: c"/bin/probe",
                working_directory: c"/project",
                args: &[c"one argument", c"--help"],
                environment: &[c"PROBE=1"],
            })?;
        }
        Ok(())
    }

    fn stop(self, host: &Host<'_>) {
        host.write_output(c"stop")
            .expect("the fake host accepts output");
    }
}

unsafe extern "C" fn write_output(context: *mut c_void, text: *const c_char) -> i32 {
    // SAFETY: this test supplies `Calls` as its context and executes serialized callbacks.
    let calls = unsafe { &mut *context.cast::<Calls>() };
    // SAFETY: the SDK borrows a valid C string through the call.
    match unsafe { CStr::from_ptr(text) }.to_bytes() {
        b"start" => calls.started = true,
        b"event" => calls.event = true,
        b"stop" => calls.stopped = true,
        _ => return ERROR,
    }
    OK
}

unsafe extern "C" fn start_process(context: *mut c_void, process: *const RawProcess) -> i32 {
    // SAFETY: this test supplies `Calls` as its context and executes serialized callbacks.
    let calls = unsafe { &mut *context.cast::<Calls>() };
    // SAFETY: the SDK lends a fully initialized v1 process descriptor.
    let process = unsafe { &*process };
    if process.struct_size != struct_size::<RawProcess>()
        || process.argc != 2
        || process.environment_count != 1
    {
        return ERROR;
    }
    // SAFETY: the request lends `argc` initialized argument pointers for this call.
    let argv = unsafe { core::slice::from_raw_parts(process.argv, 2) };
    // SAFETY: the checked descriptor lends one environment entry pointer for this call.
    let environment = unsafe { process.environment.read() };
    let text = |pointer| {
        // SAFETY: all process descriptors here point at the static C strings in TestPlugin.
        unsafe { CStr::from_ptr(pointer) }
    };
    calls.process = text(process.program) == c"/bin/probe"
        && text(process.working_directory) == c"/project"
        && text(argv[0]) == c"one argument"
        && text(argv[1]) == c"--help"
        && text(environment) == c"PROBE=1";
    OK
}

fn host(calls: &mut Calls) -> RawHost {
    RawHost {
        abi_version: ABI_VERSION,
        struct_size: struct_size::<RawHost>(),
        context: ptr::from_mut(calls).cast(),
        add_command: None,
        add_panel: None,
        add_control: None,
        set_control_text: None,
        show_panel: None,
        start_process: Some(start_process),
        stop_process: None,
        write_output: Some(write_output),
    }
}

#[test]
fn lifecycle_and_process_arguments_cross_the_ffi_bridge() {
    let mut calls = Calls::default();
    let host = host(&mut calls);
    let descriptor = Descriptor::of::<TestPlugin>(c"probe");
    let mut state = ptr::null_mut();
    // SAFETY: the test supplies a complete v1 host table, path and writable output slot.
    let status = unsafe { (descriptor.start)(&host, c"/plugins/probe".as_ptr(), &mut state) };
    assert_eq!(status, OK);
    assert!(!state.is_null());
    let mut event = RawEvent {
        struct_size: struct_size::<RawEvent>(),
        kind: 1,
        id: c"run".as_ptr(),
        panel_id: ptr::null(),
        text: ptr::null(),
        project_root: c"/project".as_ptr(),
        active_file: ptr::null(),
        status: 0,
    };
    // SAFETY: state belongs to this descriptor and the event data stays alive through the call.
    unsafe { (descriptor.event)(state, &event) };
    event.struct_size = 0;
    // SAFETY: the zero advertises a short event and its size prefix remains readable.
    unsafe { (descriptor.event)(state, &event) };
    // SAFETY: the same state returned by start is stopped once, after the event returns.
    unsafe { (descriptor.stop)(state) };
    assert!(calls.started && calls.event && calls.process && calls.stopped);
}

#[test]
fn an_undersized_host_table_is_rejected_before_reading_its_tail() {
    let host = Header {
        abi_version: ABI_VERSION,
        struct_size: struct_size::<Header>(),
    };
    let descriptor = Descriptor::of::<TestPlugin>(c"probe");
    let mut state = ptr::null_mut();
    // SAFETY: this rejection case intentionally provides only the readable common prefix.
    let status = unsafe {
        (descriptor.start)(
            ptr::from_ref(&host).cast(),
            c"/plugins/probe".as_ptr(),
            &mut state,
        )
    };
    assert_eq!(status, ERROR);
    assert!(state.is_null());
}

struct NativePlugin;

impl Plugin for NativePlugin {
    fn start(host: &Host<'_>, _: &CStr) -> PluginResult<Self> {
        if host.supports_qt_panels() {
            let mut factory_called = false;
            // SAFETY: the mock borrows this marker synchronously and supplies a fake parent;
            // the test factory does not dereference that parent or construct a real QWidget.
            unsafe {
                host.add_qt_panel(
                    c"tree",
                    c"Hierarchy",
                    widget_factory,
                    ptr::from_mut(&mut factory_called).cast(),
                )?
            };
            assert!(factory_called);
        }
        Ok(Self)
    }

    fn event(&mut self, _: &Host<'_>, _: Event<'_>) -> PluginResult<()> {
        Ok(())
    }
}

unsafe extern "C" fn widget_factory(user_data: *mut c_void, parent: *mut c_void) -> *mut c_void {
    // SAFETY: NativePlugin lends one writable bool through the synchronous registration call.
    unsafe { user_data.cast::<bool>().write(true) };
    parent
}

unsafe extern "C" fn add_qt_panel(
    context: *mut c_void,
    id: *const c_char,
    title: *const c_char,
    factory: Option<QtWidgetFactory>,
    user_data: *mut c_void,
) -> i32 {
    let Some(factory) = factory else {
        return ERROR;
    };
    // SAFETY: NativePlugin lends this NUL-terminated id through the registration call.
    let id = unsafe { CStr::from_ptr(id) };
    // SAFETY: NativePlugin lends this NUL-terminated title through the registration call.
    let title = unsafe { CStr::from_ptr(title) };
    if id != c"tree" || title != c"Hierarchy" {
        return ERROR;
    }
    let mut parent_slot = 0u8;
    let parent = ptr::from_mut(&mut parent_slot).cast();
    // SAFETY: the test's factory borrows `user_data` only this call and leaves the fake parent opaque.
    if unsafe { factory(user_data, parent) } != parent {
        return ERROR;
    }
    // SAFETY: the test supplies Calls as the context and runs these callbacks serially.
    unsafe { &mut *context.cast::<Calls>() }.registered_qt_panels += 1;
    OK
}

#[test]
fn qt_service_requires_a_complete_non_null_tail() {
    let mut calls = Calls::default();
    let core = host(&mut calls);
    let mut extended = RawHostWithQt {
        core,
        add_qt_panel: Some(add_qt_panel),
    };
    extended.core.struct_size = QT_PANEL_SIZE;
    let mut short = RawHostWithQt {
        core,
        add_qt_panel: Some(add_qt_panel),
    };
    short.core.struct_size = QT_PANEL_SIZE - 1;
    let mut absent = RawHostWithQt {
        core,
        add_qt_panel: None,
    };
    absent.core.struct_size = QT_PANEL_SIZE;
    let descriptor = Descriptor::of::<NativePlugin>(c"qt-probe");
    for table in [
        &raw const core,
        (&raw const short).cast(),
        (&raw const absent).cast(),
        (&raw const extended).cast(),
    ] {
        let mut state = ptr::null_mut();
        // SAFETY: each table contains its advertised v1 prefix and the output slot is valid.
        let result = unsafe { (descriptor.start)(table, c"/plugins/probe".as_ptr(), &mut state) };
        assert_eq!(result, OK);
        // SAFETY: state came from this descriptor and has no pending callbacks.
        unsafe { (descriptor.stop)(state) };
    }
    assert_eq!(calls.registered_qt_panels, 1);
}
