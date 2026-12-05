use core::{
    ffi::{CStr, c_char, c_void},
    ptr,
};
use std::{
    any::Any,
    panic::{AssertUnwindSafe, catch_unwind, resume_unwind},
};

use crate::raw::VisitResources;

/// A contributed file. All fields are borrowed for one visitor invocation.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Resource<'a> {
    /// ID of the contributing plugin.
    pub id: &'a CStr,
    /// Canonical absolute directory of the contributing plugin.
    pub plugin_root: &'a CStr,
    /// Canonical absolute path of the contributed file.
    pub path: &'a CStr,
}

struct Visitor<F> {
    visit: F,
    panic: Option<Box<dyn Any + Send>>,
}

unsafe extern "C" fn receive<F>(
    data: *mut c_void,
    id: *const c_char,
    plugin_root: *const c_char,
    path: *const c_char,
) where
    F: for<'a> FnMut(Resource<'a>),
{
    // SAFETY: the host invokes this synchronously and serially with our Visitor<F> pointer.
    let visitor = unsafe { &mut *data.cast::<Visitor<F>>() };
    if visitor.panic.is_some() {
        return;
    }
    let resource = Resource {
        // SAFETY: the resource ABI lends each NUL-terminated string until this call returns.
        id: unsafe { CStr::from_ptr(id) },
        // SAFETY: the host lends the canonical root for the duration of this call.
        plugin_root: unsafe { CStr::from_ptr(plugin_root) },
        // SAFETY: the host lends the canonical file path for the duration of this call.
        path: unsafe { CStr::from_ptr(path) },
    };
    visitor.panic = catch_unwind(AssertUnwindSafe(|| (visitor.visit)(resource))).err();
}

// SAFETY: callback and context must come from a live host for the current GUI call.
pub(crate) unsafe fn visit<F>(
    callback: VisitResources,
    context: *mut c_void,
    key: &CStr,
    visit: F,
) -> i32
where
    F: for<'a> FnMut(Resource<'a>),
{
    let mut visitor = Visitor { visit, panic: None };
    let data = ptr::from_mut(&mut visitor).cast();
    // SAFETY: context belongs to the current host. The host borrows key and data and
    // invokes this matching callback only during the call.
    let status = unsafe { callback(context, key.as_ptr(), receive::<F>, data) };
    if let Some(payload) = visitor.panic {
        resume_unwind(payload);
    }
    status
}
