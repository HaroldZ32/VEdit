use core::{
    ffi::{CStr, c_void},
    ptr,
};

use crate::{
    raw::{AddQtPanel, OK, QtWidgetFactory, RawHost, RawProcess, VisitResources, struct_size},
    resources::{self, Resource},
};

/// Errors returned by the synchronous host services.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[non_exhaustive]
pub enum HostError {
    /// This host table does not provide the service.
    Unavailable,
    /// The host refused the operation and returned this status.
    Refused(i32),
    /// An argument count exceeds what the ABI can represent.
    TooManyArguments,
}

impl core::fmt::Display for HostError {
    fn fmt(&self, formatter: &mut core::fmt::Formatter<'_>) -> core::fmt::Result {
        match self {
            Self::Unavailable => formatter.write_str("plugin host service is unavailable"),
            Self::Refused(status) => write!(formatter, "plugin host returned {status}"),
            Self::TooManyArguments => {
                formatter.write_str("plugin process argument count exceeds u32")
            }
        }
    }
}

impl std::error::Error for HostError {}

/// Types of host-owned controls available in a plugin dock.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
#[repr(u32)]
pub enum Control {
    Label = 1,
    Button = 2,
    Input = 3,
    Text = 4,
}

/// One asynchronous child process. All strings are UTF-8.
#[derive(Debug)]
pub struct Process<'a> {
    pub program: &'a CStr,
    pub working_directory: &'a CStr,
    pub args: &'a [&'a CStr],
    pub environment: &'a [&'a CStr],
}

/// Host services for the current GUI-thread callback.
#[derive(Debug)]
pub struct Host<'a>(
    pub(crate) &'a RawHost,
    pub(crate) Option<AddQtPanel>,
    pub(crate) Option<VisitResources>,
);

fn status(code: i32) -> Result<(), HostError> {
    match code {
        OK => Ok(()),
        code => Err(HostError::Refused(code)),
    }
}

impl Host<'_> {
    /// Register a plugin-local command.
    pub fn add_command(&self, id: &CStr, label: &CStr) -> Result<(), HostError> {
        let callback = self.0.add_command.ok_or(HostError::Unavailable)?;
        // SAFETY: the host lends its context until shutdown and reads strings synchronously.
        status(unsafe { callback(self.0.context, id.as_ptr(), label.as_ptr()) })
    }

    /// Register a plugin-local dock panel.
    pub fn add_panel(&self, id: &CStr, title: &CStr) -> Result<(), HostError> {
        let callback = self.0.add_panel.ok_or(HostError::Unavailable)?;
        // SAFETY: the host lends its context until shutdown and reads strings synchronously.
        status(unsafe { callback(self.0.context, id.as_ptr(), title.as_ptr()) })
    }

    /// Check for the optional native Qt6 dock service.
    pub const fn supports_qt_panels(&self) -> bool {
        self.1.is_some()
    }

    /// Register a dock whose contents come from a native Qt6 widget factory.
    /// Call this during plugin start.
    ///
    /// # Safety
    /// The factory must accept a borrowed parent `QWidget*` and any supplied
    /// `user_data`, must return a new direct child or null, and must finish
    /// without unwinding. Its widget must use the host's Qt6/C++ ABI. Ownership
    /// of the widget and any Qt children transfers to the host. The returned
    /// widget and its callbacks must remain valid until the host destroys them
    /// before `Plugin::stop`. The host borrows `user_data` through this call.
    pub unsafe fn add_qt_panel(
        &self,
        id: &CStr,
        title: &CStr,
        factory: QtWidgetFactory,
        user_data: *mut c_void,
    ) -> Result<(), HostError> {
        let callback = self.1.ok_or(HostError::Unavailable)?;
        // SAFETY: the GUI-thread host borrows all arguments synchronously and the caller guarantees the factory contract.
        status(unsafe {
            callback(
                self.0.context,
                id.as_ptr(),
                title.as_ptr(),
                Some(factory),
                user_data,
            )
        })
    }

    /// Check for the optional resource enumeration service.
    pub const fn supports_resources(&self) -> bool {
        self.2.is_some()
    }

    /// Visit active direct dependents' contributed files for a dotted key.
    /// The host visits in plugin-ID order. Copy fields needed after a visit.
    /// An empty result succeeds, and prefix-only hosts return `HostError::Unavailable`.
    ///
    /// ```compile_fail
    /// # fn example(host: &vedit_plugin_sdk::Host<'_>) {
    /// let mut saved = None;
    /// host.visit_resources(c"editor.palette", |resource| saved = Some(resource.path));
    /// # }
    /// ```
    pub fn visit_resources<F>(&self, key: &CStr, visitor: F) -> Result<(), HostError>
    where
        F: for<'a> FnMut(Resource<'a>),
    {
        let callback = self.2.ok_or(HostError::Unavailable)?;
        // SAFETY: the bridge read the slot from the host that owns this live context.
        status(unsafe { resources::visit(callback, self.0.context, key, visitor) })
    }

    /// Add a control to a dock registered by this plugin.
    pub fn add_control(
        &self,
        panel: &CStr,
        id: &CStr,
        kind: Control,
        text: &CStr,
    ) -> Result<(), HostError> {
        let callback = self.0.add_control.ok_or(HostError::Unavailable)?;
        // SAFETY: the GUI-thread host reads the strings synchronously, and kind is a v1 control.
        status(unsafe {
            callback(
                self.0.context,
                panel.as_ptr(),
                id.as_ptr(),
                kind as u32,
                text.as_ptr(),
            )
        })
    }

    /// Replace the text of a dock control owned by this plugin.
    pub fn set_control_text(&self, panel: &CStr, id: &CStr, text: &CStr) -> Result<(), HostError> {
        let callback = self.0.set_control_text.ok_or(HostError::Unavailable)?;
        // SAFETY: the host lends its context until shutdown and reads strings synchronously.
        status(unsafe { callback(self.0.context, panel.as_ptr(), id.as_ptr(), text.as_ptr()) })
    }

    /// Bring a dock panel owned by this plugin into view.
    pub fn show_panel(&self, id: &CStr) -> Result<(), HostError> {
        let callback = self.0.show_panel.ok_or(HostError::Unavailable)?;
        // SAFETY: the host lends its context until shutdown and reads the id synchronously.
        status(unsafe { callback(self.0.context, id.as_ptr()) })
    }

    /// Schedule a process with terminal output and a later exit event.
    pub fn start_process(&self, process: &Process<'_>) -> Result<(), HostError> {
        let callback = self.0.start_process.ok_or(HostError::Unavailable)?;
        let argc = u32::try_from(process.args.len()).map_err(|_| HostError::TooManyArguments)?;
        let environment_count =
            u32::try_from(process.environment.len()).map_err(|_| HostError::TooManyArguments)?;
        let argv: Vec<_> = process.args.iter().map(|arg| arg.as_ptr()).collect();
        let environment: Vec<_> = process
            .environment
            .iter()
            .map(|entry| entry.as_ptr())
            .collect();
        let request = RawProcess {
            struct_size: struct_size::<RawProcess>(),
            program: process.program.as_ptr(),
            working_directory: process.working_directory.as_ptr(),
            argv: if argv.is_empty() {
                ptr::null()
            } else {
                argv.as_ptr()
            },
            argc,
            environment: if environment.is_empty() {
                ptr::null()
            } else {
                environment.as_ptr()
            },
            environment_count,
        };
        // SAFETY: request, pointer arrays and their strings stay alive until the host copies them.
        status(unsafe { callback(self.0.context, &raw const request) })
    }

    /// Ask the host to cancel the running process owned by this plugin.
    pub fn stop_process(&self) -> Result<(), HostError> {
        let callback = self.0.stop_process.ok_or(HostError::Unavailable)?;
        // SAFETY: the host context remains valid for the GUI-thread callback.
        status(unsafe { callback(self.0.context) })
    }

    /// Append UTF-8 text to the host's output surface.
    pub fn write_output(&self, text: &CStr) -> Result<(), HostError> {
        let callback = self.0.write_output.ok_or(HostError::Unavailable)?;
        // SAFETY: the host lends its context until shutdown and reads the text synchronously.
        status(unsafe { callback(self.0.context, text.as_ptr()) })
    }
}
