//! Rust bindings for the VEdit v1 plugin ABI.

use core::ffi::CStr;

mod bridge;
mod event;
mod host;
mod raw;
mod resources;

#[doc(hidden)]
pub use bridge::Descriptor;
pub use event::{Event, EventKind};
pub use host::{Control, Host, HostError, Process};
pub use raw::QtWidgetFactory;
pub use resources::Resource;

/// Errors from plugin code. The SDK reports them through the host output service.
pub type PluginResult<T> = Result<T, Box<dyn std::error::Error>>;

/// Implement this trait and call [`export_plugin!`] at crate level in a `cdylib`.
pub trait Plugin: Sized + 'static {
    /// Register commands and panels and return one instance of plugin state.
    fn start(host: &Host<'_>, plugin_root: &CStr) -> PluginResult<Self>;

    /// Handle a GUI-thread event.
    fn event(&mut self, host: &Host<'_>, event: Event<'_>) -> PluginResult<()>;

    /// Release any private resources while the host table is still valid.
    fn stop(self, _host: &Host<'_>) {}
}

/// Export the v1 query symbol for one plugin type and a static C string ID.
///
/// Invoke once per library. The ID must match the package's `plugin.json`.
#[macro_export]
macro_rules! export_plugin {
    ($plugin:ty, $id:expr $(,)?) => {
        #[doc(hidden)]
        // SAFETY: the cdylib exports exactly one VEdit ABI query symbol.
        #[unsafe(no_mangle)]
        pub extern "C" fn vedit_plugin_query_v1() -> *const $crate::Descriptor {
            static DESCRIPTOR: $crate::Descriptor = $crate::Descriptor::of::<$plugin>($id);
            &raw const DESCRIPTOR
        }
    };
}
