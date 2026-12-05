use super::*;
use crate::{HostError, raw::ResourceVisitor};
use std::panic::{AssertUnwindSafe, catch_unwind};

unsafe extern "C" fn visit_resources(
    _context: *mut c_void,
    key: *const c_char,
    visit: ResourceVisitor,
    data: *mut c_void,
) -> i32 {
    // SAFETY: the Rust caller lends the NUL-terminated key until this function returns.
    match unsafe { CStr::from_ptr(key) }.to_bytes() {
        b"panel.help" => {}
        b"panel.empty" => return OK,
        _ => return ERROR,
    }
    for id in [c"first", c"second"] {
        let root = c"/plugins/fixture".to_owned();
        let path = c"/plugins/fixture/help.txt".to_owned();
        // SAFETY: all three strings remain live for this invocation and data is forwarded unchanged.
        unsafe { visit(data, id.as_ptr(), root.as_ptr(), path.as_ptr()) };
    }
    OK
}

struct ResourcePlugin;

impl Plugin for ResourcePlugin {
    fn start(host: &Host<'_>, root: &CStr) -> PluginResult<Self> {
        let mut ids = Vec::new();
        let result = host.visit_resources(c"panel.help", |resource| {
            assert_eq!(resource.plugin_root, c"/plugins/fixture");
            assert_eq!(resource.path, c"/plugins/fixture/help.txt");
            ids.push(resource.id.to_owned());
        });
        if root == c"/available" {
            assert!(host.supports_resources());
            assert_eq!(result, Ok(()));
            assert_eq!(
                ids.iter().map(|id| id.as_c_str()).collect::<Vec<_>>(),
                [c"first", c"second"]
            );
            assert_eq!(
                host.visit_resources(c"panel.empty", |_| panic!("no matches expected")),
                Ok(())
            );
            assert_eq!(
                host.visit_resources(c"panel.invalid", |_| panic!("no matches expected")),
                Err(HostError::Refused(ERROR))
            );

            let mut calls = 0;
            let result = catch_unwind(AssertUnwindSafe(|| {
                host.visit_resources(c"panel.help", |_| {
                    calls += 1;
                    panic!("visitor panic");
                })
            }));
            assert!(result.is_err());
            assert_eq!(calls, 1);
        } else {
            assert!(!host.supports_resources());
            assert_eq!(result, Err(HostError::Unavailable));
            assert!(ids.is_empty());
        }
        Ok(Self)
    }

    fn event(&mut self, _host: &Host<'_>, _event: Event<'_>) -> PluginResult<()> {
        Ok(())
    }
}

#[test]
fn resource_service_respects_short_tables_and_borrows_callback_fields() {
    let mut calls = Calls::default();
    let core = host(&mut calls);
    let qt = RawHostWithQt {
        core: RawHost {
            struct_size: QT_PANEL_SIZE,
            ..core
        },
        add_qt_panel: None,
    };
    let table = |size, visit_resources| RawHostWithResources {
        qt: RawHostWithQt {
            core: RawHost {
                struct_size: size,
                ..core
            },
            add_qt_panel: None,
        },
        visit_resources,
    };
    let short = table(RESOURCES_SIZE - 1, Some(visit_resources));
    let absent = table(RESOURCES_SIZE, None);
    let full = table(RESOURCES_SIZE, Some(visit_resources));
    let descriptor = Descriptor::of::<ResourcePlugin>(c"probe");
    for (table, root) in [
        (&raw const core, c"/unavailable"),
        ((&raw const qt).cast(), c"/unavailable"),
        ((&raw const short).cast(), c"/unavailable"),
        ((&raw const absent).cast(), c"/unavailable"),
        ((&raw const full).cast(), c"/available"),
    ] {
        let mut state = ptr::null_mut();
        // SAFETY: each live table contains its advertised prefix and supplies writable state.
        let status = unsafe { (descriptor.start)(table, root.as_ptr(), &mut state) };
        assert_eq!(status, OK);
        // SAFETY: this instance belongs to this descriptor and is stopped only once.
        unsafe { (descriptor.stop)(state) };
    }
}
