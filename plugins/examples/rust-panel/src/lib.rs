use std::ffi::{CStr, CString};

use vedit_plugin_sdk::{
    Control, Event, EventKind, Host, HostError, Plugin, PluginResult, export_plugin,
};

const PANEL: &CStr = c"status";
const ACTIVITY: &CStr = c"activity";

struct RustPanel;

fn write_resources(host: &Host<'_>) -> Result<(), HostError> {
    if !host.supports_resources() {
        return Ok(());
    }
    let mut output = Ok(());
    host.visit_resources(c"panel.help", |resource| {
        output = output.and_then(|()| {
            for field in [resource.id, resource.plugin_root, resource.path] {
                host.write_output(field)?;
                host.write_output(c"\n")?;
            }
            Ok(())
        });
    })?;
    output
}

impl Plugin for RustPanel {
    fn start(host: &Host<'_>, _plugin_root: &CStr) -> PluginResult<Self> {
        host.add_command(c"show", c"Show Rust Panel")?;
        host.add_panel(PANEL, c"Rust Plugin")?;
        host.add_control(PANEL, ACTIVITY, Control::Text, c"Rust plugin ready")?;
        host.add_control(PANEL, c"ack", Control::Button, c"Acknowledge")?;
        host.add_control(PANEL, c"note", Control::Input, c"")?;
        Ok(Self)
    }

    fn event(&mut self, host: &Host<'_>, event: Event<'_>) -> PluginResult<()> {
        let message = match (event.kind, event.panel_id, event.id) {
            (EventKind::Command, _, "show") => {
                host.show_panel(PANEL)?;
                write_resources(host)?;
                String::from("Rust command invoked")
            }
            (EventKind::Control, "status", "ack") => String::from("Rust button clicked"),
            (EventKind::Control, "status", "note") => format!("Rust note: {}", event.text),
            (EventKind::ActiveFileChanged, _, _) => {
                format!("Rust active file: {}", event.active_file)
            }
            (EventKind::DocumentSaved, _, _) => format!("Rust saved file: {}", event.text),
            _ => return Ok(()),
        };
        let text = CString::new(message)?;
        host.set_control_text(PANEL, ACTIVITY, &text)?;
        let output = CString::new(format!("{}\n", text.to_str()?))?;
        host.write_output(&output)?;
        Ok(())
    }
}

export_plugin!(RustPanel, c"rust-panel");
