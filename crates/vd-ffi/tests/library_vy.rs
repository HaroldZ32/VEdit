//! End-to-end C ABI tests for filelist `-v` and `-y` expansion and library
//! resolution across `vd_project_expand_v3` and `vd_catalog_start_v2`.

use std::ffi::{c_char, CStr, CString};
use std::fs;
use std::path::{Path, PathBuf};
use std::ptr;
use std::time::{Duration, Instant};

use vd_ffi::capi::{
    VdCatalogOptions, VdModuleCatalog, VdProjectInfo, VdStringList, VD_STATUS_READY,
};
use vd_ffi::catalog::{vd_catalog_poll, vd_catalog_start_v2, vd_module_catalog_free};
use vd_ffi::project::{vd_project_expand_v3, vd_project_info_free, vd_project_poll};
use vd_ffi::service::{vd_service_create, vd_service_destroy};

fn slang_binary() -> PathBuf {
    if let Some(value) = std::env::var_os("VEDIT_SLANG") {
        return PathBuf::from(value);
    }
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../build/slang/out/slang")
}

struct CList {
    _owned: Vec<CString>,
    _raw: Vec<*mut c_char>,
    list: VdStringList,
}

impl CList {
    fn new(values: &[String]) -> Self {
        let owned: Vec<CString> = values
            .iter()
            .map(|value| {
                CString::new(value.as_str())
                    .unwrap_or_else(|error| panic!("invalid C string: {error}"))
            })
            .collect();
        let mut raw: Vec<*mut c_char> = owned.iter().map(|s| s.as_ptr().cast_mut()).collect();
        let list = VdStringList {
            count: raw.len(),
            items: if raw.is_empty() {
                ptr::null_mut()
            } else {
                raw.as_mut_ptr()
            },
        };
        Self {
            _owned: owned,
            _raw: raw,
            list,
        }
    }

    fn as_ptr(&self) -> *const VdStringList {
        &raw const self.list
    }
}

unsafe fn read_string_list(list: &VdStringList) -> Vec<String> {
    if list.items.is_null() || list.count == 0 {
        return Vec::new();
    }
    let slice = std::slice::from_raw_parts(list.items, list.count);
    slice
        .iter()
        .filter(|ptr| !ptr.is_null())
        .map(|ptr| CStr::from_ptr(*ptr).to_string_lossy().into_owned())
        .collect()
}

fn write_file(path: &Path, body: &str) {
    if let Some(parent) = path.parent() {
        fs::create_dir_all(parent)
            .unwrap_or_else(|error| panic!("mkdir {}: {error}", parent.display()));
    }
    fs::write(path, body).unwrap_or_else(|error| panic!("write {}: {error}", path.display()));
}

#[test]
fn ffi_expands_v_and_y_separately_and_resolves_them_in_catalog_v2() {
    let temp = tempfile::Builder::new()
        .prefix("vd-ffi-vy-")
        .tempdir()
        .unwrap_or_else(|error| panic!("tempdir: {error}"));
    let root = temp.path();

    let top = root.join("rtl/top.sv");
    let lib_file = root.join("libs/cells.v");
    let y_dir = root.join("ydir");
    let y_mod = y_dir.join("leaf_y.sv");
    let filelist = root.join("proj.f");

    write_file(
        &top,
        "\
module top(input logic clk, output logic q);
  logic mid;
  cell_v u0(.a(clk), .y(mid));
  leaf_y u1(.a(mid), .y(q));
endmodule
",
    );
    write_file(
        &lib_file,
        "\
module cell_v(input logic a, output logic y);
  assign y = a;
endmodule
module unused_v(input logic a, output logic y);
  assign y = ~a;
endmodule
",
    );
    write_file(
        &y_mod,
        "\
module leaf_y(input logic a, output logic y);
  assign y = a;
endmodule
",
    );
    write_file(&filelist, "rtl/top.sv\n-v libs/cells.v\n-y ydir\n");

    unsafe {
        let service = vd_service_create();
        assert!(!service.is_null());

        let c_root = CString::new(root.to_string_lossy().as_ref())
            .unwrap_or_else(|error| panic!("c_root: {error}"));
        let c_filelists = CList::new(&[filelist.to_string_lossy().into_owned()]);
        let job = vd_project_expand_v3(
            service,
            c_root.as_ptr(),
            c_filelists.as_ptr(),
            ptr::null(),
            ptr::null(),
            ptr::null(),
            ptr::null(),
        );
        assert_ne!(job, 0, "vd_project_expand_v3 returned job 0");

        let mut info = std::mem::zeroed::<VdProjectInfo>();
        let deadline = Instant::now() + Duration::from_secs(10);
        loop {
            let status = vd_project_poll(service, job, &raw mut info);
            if status == VD_STATUS_READY {
                break;
            }
            assert!(
                Instant::now() < deadline,
                "project expand timed out (status={status})"
            );
            std::thread::sleep(Duration::from_millis(10));
        }

        let files = read_string_list(&info.files);
        let lib_files = read_string_list(&info.lib_files);
        let lib_dirs = read_string_list(&info.lib_dirs);
        vd_project_info_free(&raw mut info);

        assert_eq!(files.len(), 1, "only primary files in `files`: {files:?}");
        assert!(files[0].ends_with("rtl/top.sv"), "{files:?}");
        assert_eq!(lib_files.len(), 1, "expected 1 -v lib_file: {lib_files:?}");
        assert!(lib_files[0].ends_with("libs/cells.v"), "{lib_files:?}");
        assert_eq!(lib_dirs.len(), 1, "expected 1 -y lib_dir: {lib_dirs:?}");
        assert!(lib_dirs[0].ends_with("ydir"), "{lib_dirs:?}");

        let slang = slang_binary();
        if slang.exists() {
            let c_slang = CString::new(slang.to_string_lossy().as_ref())
                .unwrap_or_else(|error| panic!("c_slang: {error}"));
            let c_files = CList::new(&files);
            let c_lib_files = CList::new(&lib_files);
            let c_lib_dirs = CList::new(&lib_dirs);
            let options = VdCatalogOptions {
                slang_binary: c_slang.as_ptr(),
                include_dirs: VdStringList {
                    count: 0,
                    items: ptr::null_mut(),
                },
                defines: VdStringList {
                    count: 0,
                    items: ptr::null_mut(),
                },
                timeout_ms: 30_000,
                max_json_bytes: 0,
                max_files: 0,
                top: ptr::null(),
            };
            let cat_job = vd_catalog_start_v2(
                service,
                c_files.as_ptr(),
                &raw const options,
                c_lib_files.as_ptr(),
                c_lib_dirs.as_ptr(),
            );
            assert_ne!(cat_job, 0, "vd_catalog_start_v2 returned job 0");

            let mut result = std::mem::zeroed::<VdModuleCatalog>();
            let deadline = Instant::now() + Duration::from_secs(30);
            loop {
                let status = vd_catalog_poll(service, cat_job, &raw mut result);
                if status == VD_STATUS_READY {
                    break;
                }
                assert!(
                    Instant::now() < deadline,
                    "catalog poll timed out (status={status})"
                );
                std::thread::sleep(Duration::from_millis(20));
            }
            let modules = std::slice::from_raw_parts(result.modules.items, result.modules.count);
            let names: Vec<String> = modules
                .iter()
                .map(|m| CStr::from_ptr(m.name).to_string_lossy().into_owned())
                .collect();
            vd_module_catalog_free(&raw mut result);

            assert!(names.contains(&"top".to_string()), "{names:?}");
            assert!(names.contains(&"cell_v".to_string()), "{names:?}");
            assert!(names.contains(&"leaf_y".to_string()), "{names:?}");
            assert!(
                !names.contains(&"unused_v".to_string()),
                "unused -v module must not be catalogued: {names:?}"
            );
        }

        vd_service_destroy(service);
    }
}
