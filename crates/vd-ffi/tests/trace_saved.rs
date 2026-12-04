use serde_json::{json, Value};
use std::ffi::{c_char, CStr, CString};
use std::fs;
use std::path::{Path, PathBuf};
use std::ptr;
use std::time::{Duration, Instant};
use vd_ffi::capi::{
    vd_string_free, VdHierOptions, VdStringList, VD_STATUS_PENDING, VD_STATUS_READY,
};
use vd_ffi::deeplint::{
    vd_hier_release, vd_hier_trace_poll_at_signal, vd_hier_trace_prepare,
    vd_hier_trace_prepare_poll,
};
use vd_ffi::service::{vd_service_create, vd_service_destroy, VdService};

fn c_path(path: &Path) -> CString {
    CString::new(path.as_os_str().as_encoded_bytes())
        .unwrap_or_else(|error| panic!("invalid C fixture path {path:?}: {error}"))
}

struct Service(*mut VdService);

impl Service {
    fn new() -> Self {
        let service = vd_service_create();
        assert!(!service.is_null());
        Self(service)
    }

    fn prepare(&self, root: &Path, cache: &Path, slang: &Path, force: bool) -> Job<'_> {
        let root_c = c_path(root);
        let cache_c = c_path(cache);
        let slang_c = c_path(slang);
        let top = c_path(&root.join("top.sv"));
        let leaf = c_path(&root.join("leaf.sv"));
        let mut paths = [top.as_ptr().cast_mut(), leaf.as_ptr().cast_mut()];
        let files = VdStringList {
            count: paths.len(),
            items: paths.as_mut_ptr(),
        };
        let list = || VdStringList {
            count: 0,
            items: ptr::null_mut(),
        };
        let options = VdHierOptions {
            slang_binary: slang_c.as_ptr(),
            top: ptr::null(),
            include_dirs: list(),
            defines: list(),
            timeout_ms: 0,
            max_instances: 0,
            max_files: 0,
        };
        // SAFETY: all borrowed C inputs live through the enqueue operation.
        let id = unsafe {
            vd_hier_trace_prepare(
                self.0,
                &files,
                &options,
                root_c.as_ptr(),
                ptr::null(),
                ptr::null(),
                cache_c.as_ptr(),
                u32::from(force),
            )
        };
        assert_ne!(id, 0);
        Job { service: self, id }
    }
}

impl Drop for Service {
    fn drop(&mut self) {
        // SAFETY: jobs borrow the service, and this drop owns its live handle.
        unsafe { vd_service_destroy(self.0) };
    }
}

struct Job<'a> {
    service: &'a Service,
    id: u64,
}

impl Job<'_> {
    fn preparation(&self) -> Result<Value, i32> {
        self.poll(|out| {
            // SAFETY: the service, job and one writable out pointer are live.
            unsafe { vd_hier_trace_prepare_poll(self.service.0, self.id, out) }
        })
    }

    fn query(&self, root: &Path, direction: u32) -> Value {
        let path = c_path(&root.join("top.sv"));
        self.poll(|out| {
            // SAFETY: the path and one writable out pointer live through the poll.
            unsafe {
                vd_hier_trace_poll_at_signal(
                    self.service.0,
                    self.id,
                    path.as_ptr(),
                    1,
                    7,
                    direction,
                    ptr::null(),
                    out,
                )
            }
        })
        .unwrap_or_else(|status| panic!("signal trace query status {status}"))
    }

    fn poll(&self, call: impl Fn(*mut *mut c_char) -> i32) -> Result<Value, i32> {
        let until = Instant::now() + Duration::from_secs(10);
        let mut out = ptr::null_mut();
        loop {
            match call(&mut out) {
                VD_STATUS_PENDING => {
                    assert!(
                        Instant::now() < until,
                        "trace job took more than 10 seconds"
                    );
                    std::thread::sleep(Duration::from_millis(1));
                }
                VD_STATUS_READY => {
                    assert!(!out.is_null());
                    // SAFETY: the ABI transfers ownership of a null-terminated string on ready.
                    let json = unsafe {
                        let parsed = serde_json::from_slice(CStr::from_ptr(out).to_bytes());
                        vd_string_free(out);
                        parsed
                    };
                    return Ok(
                        json.unwrap_or_else(|error| panic!("invalid trace result JSON: {error}"))
                    );
                }
                error => return Err(error),
            }
        }
    }
}

impl Drop for Job<'_> {
    fn drop(&mut self) {
        // SAFETY: the service remains alive for the job's entire lifetime.
        unsafe { vd_hier_release(self.service.0, self.id) };
    }
}

#[cfg(unix)]
#[test]
fn failed_compiler_with_a_usable_ast_leaves_a_good_cache_unchanged() -> std::io::Result<()> {
    use std::os::unix::fs::PermissionsExt;

    let space = tempfile::tempdir()?;
    let root = space.path().join("partial-project");
    fs::create_dir(&root)?;
    let cache = space.path().join("state/trace.v1");
    let slang = std::env::var_os("VEDIT_SLANG")
        .map_or_else(
            || PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../build/slang/out/slang"),
            PathBuf::from,
        )
        .canonicalize()?;
    let wrapper = space.path().join("partial-slang");
    std::os::unix::fs::symlink(slang, space.path().join("actual-slang"))?;
    fs::write(
        &wrapper,
        "#!/bin/sh\n\"${0%/*}/actual-slang\" \"$@\"\nexit 61\n",
    )?;
    fs::set_permissions(&wrapper, fs::Permissions::from_mode(0o700))?;
    fs::write(
        root.join("leaf.sv"),
        include_str!("../../../tests/fixtures/signal_trace/leaf.sv"),
    )?;
    fs::write(
        root.join("top.sv"),
        include_str!("../../../tests/fixtures/signal_trace/top.sv"),
    )?;

    let service = Service::new();
    let partial = service.prepare(&root, &cache, &wrapper, false);
    let status = partial
        .preparation()
        .unwrap_or_else(|code| panic!("initial partial: {code}"));
    assert!(status["partial"]
        .as_str()
        .is_some_and(|warning| warning.contains("61")));
    assert_eq!(
        partial.query(&root, 0)["roots"][0]["children"][0]["from"],
        "top.u0.q"
    );
    assert!(
        !cache.exists(),
        "initial partial data is queryable in its temporary index"
    );
    drop(partial);

    let real_slang = space.path().join("actual-slang");
    let good = service.prepare(&root, &cache, &real_slang, true);
    assert!(good.preparation().is_ok());
    let before = fs::read(&cache)?;
    let failed = service.prepare(&root, &cache, &wrapper, true);
    assert!(
        failed.preparation().is_err(),
        "partial data cannot replace a complete generation"
    );
    assert_eq!(fs::read(&cache)?, before);
    assert_eq!(
        good.query(&root, 0)["roots"][0]["children"][0]["from"],
        "top.u0.q"
    );
    Ok(())
}

#[test]
fn saved_trace_round_trips_refreshes_and_survives_failed_replacement() -> std::io::Result<()> {
    let space = tempfile::tempdir()?;
    let root = space.path().join("project");
    fs::create_dir(&root)?;
    let cache = space.path().join("state/trace.v1");
    let slang = std::env::var_os("VEDIT_SLANG").map_or_else(
        || PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../build/slang/out/slang"),
        PathBuf::from,
    );
    let no_compiler = PathBuf::from("/bin/false");
    let leaf = root.join("leaf.sv");
    let leaf_text = include_str!("../../../tests/fixtures/signal_trace/leaf.sv");
    fs::write(&leaf, leaf_text)?;
    fs::write(
        root.join("top.sv"),
        include_str!("../../../tests/fixtures/signal_trace/top.sv"),
    )?;

    let cold_start = Instant::now();
    let service = Service::new();
    let cold = service.prepare(&root, &cache, &slang, false);
    let cold_status = cold
        .preparation()
        .unwrap_or_else(|status| panic!("cold prepare status {status}"));
    let cold_elapsed = cold_start.elapsed();
    assert_eq!(cold_status["cached"], false);
    assert_eq!(cold_status["stale"], false);
    assert!(cache.is_file(), "prepare publishes before a trace query");
    assert!(cold_status["dependencies"]
        .as_array()
        .is_some_and(|paths| paths.contains(&json!(leaf))));
    let driver = cold.query(&root, 0);
    let endpoint = |answer: &Value| answer["roots"][0]["children"][0]["peerLocation"].clone();
    assert_eq!(
        driver["roots"][0]["children"][0]["from"], "top.u0.q",
        "{driver}"
    );
    assert_eq!(endpoint(&driver)["line"], 0, "{driver}");
    let load = cold.query(&root, 1);
    assert_eq!(
        load["roots"][0]["children"][0]["to"], "top.merged",
        "{load}"
    );
    let hot_start = Instant::now();
    for _ in 0..20 {
        assert_eq!(cold.query(&root, 0)["roots"], driver["roots"]);
        assert_eq!(cold.query(&root, 1)["roots"], load["roots"]);
    }
    let hot_elapsed = hot_start.elapsed();
    drop(cold);
    drop(service);

    fs::write(&leaf, format!("// saved source moved\n{leaf_text}"))?;
    let reopened_start = Instant::now();
    let service = Service::new();
    let reopened = service.prepare(&root, &cache, &no_compiler, false);
    let reopened_status = reopened.preparation().unwrap_or_else(|status| {
        panic!("reopen without a working compiler returned status {status}")
    });
    let reopened_elapsed = reopened_start.elapsed();
    assert_eq!(reopened_status["cached"], true);
    assert_eq!(reopened_status["stale"], true);
    assert_eq!(reopened.query(&root, 0)["roots"], driver["roots"]);

    let refresh_start = Instant::now();
    let refresh = service.prepare(&root, &cache, &slang, true);
    let refreshed = refresh
        .preparation()
        .unwrap_or_else(|status| panic!("explicit refresh returned status {status}"));
    let refresh_elapsed = refresh_start.elapsed();
    assert_eq!(refreshed["cached"], false);
    assert_eq!(refreshed["stale"], false);
    assert_eq!(endpoint(&refresh.query(&root, 0))["line"], 1);
    assert_eq!(
        endpoint(&reopened.query(&root, 0))["line"],
        0,
        "an open generation stays immutable"
    );
    drop(reopened);

    let before_failed_refresh = fs::read(&cache)?;
    let failed = service.prepare(&root, &cache, &no_compiler, true);
    assert!(failed.preparation().is_err());
    drop(failed);
    assert_eq!(fs::read(&cache)?, before_failed_refresh);
    assert_eq!(endpoint(&refresh.query(&root, 0))["line"], 1);
    drop(refresh);

    let unrelated_root = space.path().join("different");
    fs::create_dir(&unrelated_root)?;
    let unrelated = service.prepare(&unrelated_root, &cache, &no_compiler, false);
    assert!(
        unrelated.preparation().is_err(),
        "another project cannot reuse this graph"
    );
    drop(unrelated);

    let mut corrupted = before_failed_refresh;
    let last = corrupted.len() - 1;
    corrupted[last] ^= 1;
    fs::write(&cache, corrupted)?;
    let corrected = service.prepare(&root, &cache, &slang, false);
    assert_eq!(
        corrected
            .preparation()
            .unwrap_or_else(|status| panic!("corrupt-cache recovery returned status {status}"))
            ["cached"],
        false
    );
    assert_eq!(endpoint(&corrected.query(&root, 0))["line"], 1);
    println!("saved trace 2 files, 40 hot queries: cold={cold_elapsed:?} reopen={reopened_elapsed:?} hot_total={hot_elapsed:?} refresh={refresh_elapsed:?}");
    Ok(())
}
