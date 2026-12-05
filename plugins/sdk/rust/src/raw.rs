use core::ffi::{c_char, c_void};

pub(crate) const ABI_VERSION: u32 = 1;
pub(crate) const OK: i32 = 0;
pub(crate) const ERROR: i32 = -1;

pub(crate) const fn struct_size<T>() -> u32 {
    const { assert!(size_of::<T>() <= u32::MAX as usize) };
    size_of::<T>() as u32
}

#[repr(C)]
pub(crate) struct Header {
    pub abi_version: u32,
    pub struct_size: u32,
}

#[repr(C)]
pub(crate) struct RawProcess {
    pub struct_size: u32,
    pub program: *const c_char,
    pub working_directory: *const c_char,
    pub argv: *const *const c_char,
    pub argc: u32,
    pub environment: *const *const c_char,
    pub environment_count: u32,
}

#[repr(C)]
pub(crate) struct RawEvent {
    pub struct_size: u32,
    pub kind: u32,
    pub id: *const c_char,
    pub panel_id: *const c_char,
    pub text: *const c_char,
    pub project_root: *const c_char,
    pub active_file: *const c_char,
    pub status: i32,
}

type OneString = unsafe extern "C" fn(*mut c_void, *const c_char) -> i32;
type TwoStrings = unsafe extern "C" fn(*mut c_void, *const c_char, *const c_char) -> i32;

/// Qt6 factory taking opaque user data and a parent `QWidget*`.
///
/// It returns a new direct child `QWidget*`, or null on failure.
pub type QtWidgetFactory = unsafe extern "C" fn(*mut c_void, *mut c_void) -> *mut c_void;

pub(crate) type AddQtPanel = unsafe extern "C" fn(
    *mut c_void,
    *const c_char,
    *const c_char,
    Option<QtWidgetFactory>,
    *mut c_void,
) -> i32;

#[derive(Clone, Copy, Debug)]
#[repr(C)]
pub(crate) struct RawHost {
    pub abi_version: u32,
    pub struct_size: u32,
    pub context: *mut c_void,
    pub add_command: Option<TwoStrings>,
    pub add_panel: Option<TwoStrings>,
    pub add_control: Option<
        unsafe extern "C" fn(*mut c_void, *const c_char, *const c_char, u32, *const c_char) -> i32,
    >,
    pub set_control_text: Option<
        unsafe extern "C" fn(*mut c_void, *const c_char, *const c_char, *const c_char) -> i32,
    >,
    pub show_panel: Option<OneString>,
    pub start_process: Option<unsafe extern "C" fn(*mut c_void, *const RawProcess) -> i32>,
    pub stop_process: Option<unsafe extern "C" fn(*mut c_void) -> i32>,
    pub write_output: Option<OneString>,
}

#[repr(C)]
pub(crate) struct RawHostWithQt {
    pub core: RawHost,
    pub add_qt_panel: Option<AddQtPanel>,
}

pub(crate) const QT_PANEL_SIZE: u32 =
    (core::mem::offset_of!(RawHostWithQt, add_qt_panel) + size_of::<Option<AddQtPanel>>()) as u32;

pub(crate) type ResourceVisitor =
    unsafe extern "C" fn(*mut c_void, *const c_char, *const c_char, *const c_char);

pub(crate) type VisitResources =
    unsafe extern "C" fn(*mut c_void, *const c_char, ResourceVisitor, *mut c_void) -> i32;

#[repr(C)]
pub(crate) struct RawHostWithResources {
    pub qt: RawHostWithQt,
    pub visit_resources: Option<VisitResources>,
}

pub(crate) const RESOURCES_SIZE: u32 =
    (core::mem::offset_of!(RawHostWithResources, visit_resources)
        + size_of::<Option<VisitResources>>()) as u32;
