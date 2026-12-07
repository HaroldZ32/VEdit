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
    vd_hier_trace_prepare_poll, vd_hier_trace_start,
};
use vd_ffi::service::{vd_service_create, vd_service_destroy, VdService};

#[cfg(target_os = "linux")]
#[path = "trace_saved/deadline.rs"]
mod trace_deadline;

fn c_path(path: &Path) -> CString {
    CString::new(path.as_os_str().as_encoded_bytes())
        .unwrap_or_else(|error| panic!("invalid C fixture path {path:?}: {error}"))
}

// Saved trace tests share the process-wide worker's four job slots.
static TRACE_WORKER: std::sync::Mutex<()> = std::sync::Mutex::new(());

fn serial_trace_test() -> std::sync::MutexGuard<'static, ()> {
    TRACE_WORKER
        .lock()
        .unwrap_or_else(std::sync::PoisonError::into_inner)
}

struct Service(*mut VdService);

impl Service {
    fn new() -> Self {
        let service = vd_service_create();
        assert!(!service.is_null());
        Self(service)
    }

    fn prepare(&self, root: &Path, cache: &Path, slang: &Path, force: bool) -> Job<'_> {
        self.prepare_with_file_limit(root, cache, slang, force, 0)
    }

    fn prepare_with_file_limit(
        &self,
        root: &Path,
        cache: &Path,
        slang: &Path,
        force: bool,
        max_files: usize,
    ) -> Job<'_> {
        self.start(root, slang, Some((cache, force)), 0, max_files)
    }

    fn start(
        &self,
        root: &Path,
        slang: &Path,
        saved: Option<(&Path, bool)>,
        timeout_ms: u64,
        max_files: usize,
    ) -> Job<'_> {
        let root_c = c_path(root);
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
            timeout_ms,
            max_instances: 0,
            max_files,
        };
        let id = match saved {
            Some((cache, force)) => {
                let cache_c = c_path(cache);
                // SAFETY: all borrowed C inputs live through the enqueue operation.
                unsafe {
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
                }
            }
            None => {
                // SAFETY: all borrowed C inputs live through the enqueue operation.
                unsafe { vd_hier_trace_start(self.0, &files, &options, root_c.as_ptr()) }
            }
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
        self.preparation_within(Duration::from_secs(10))
    }

    fn preparation_within(&self, budget: Duration) -> Result<Value, i32> {
        self.poll(budget, |out| {
            // SAFETY: the service, job and one writable out pointer are live.
            unsafe { vd_hier_trace_prepare_poll(self.service.0, self.id, out) }
        })
    }

    fn preparation_with_context(&self, context: &str) -> std::io::Result<Value> {
        self.preparation()
            .map_err(|status| std::io::Error::other(format!("{context}: status {status}")))
    }

    fn query(&self, root: &Path, direction: u32) -> Value {
        self.query_within(root, direction, Duration::from_secs(10))
            .unwrap_or_else(|status| panic!("signal trace query status {status}"))
    }

    fn query_within(&self, root: &Path, direction: u32, budget: Duration) -> Result<Value, i32> {
        let path = c_path(&root.join("top.sv"));
        self.poll(budget, |out| {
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
    }

    fn poll(&self, budget: Duration, call: impl Fn(*mut *mut c_char) -> i32) -> Result<Value, i32> {
        let until = Instant::now() + budget;
        let mut out = ptr::null_mut();
        loop {
            match call(&mut out) {
                VD_STATUS_PENDING => {
                    assert!(
                        Instant::now() < until,
                        "trace job took more than {budget:?}"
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

    let _worker = serial_trace_test();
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
fn cached_trace_uses_current_file_count_advisory_without_rebuilding() -> std::io::Result<()> {
    let _worker = serial_trace_test();
    let space = tempfile::tempdir()?;
    let root = space.path().canonicalize()?;
    let cache = root.join("state/trace.v1");
    let slang = std::env::var_os("VEDIT_SLANG").map_or_else(
        || PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../build/slang/out/slang"),
        PathBuf::from,
    );
    fs::write(
        root.join("leaf.sv"),
        include_str!("../../../tests/fixtures/signal_trace/leaf.sv"),
    )?;
    fs::write(
        root.join("top.sv"),
        include_str!("../../../tests/fixtures/signal_trace/top.sv"),
    )?;

    let service = Service::new();
    let legacy = service.prepare_with_file_limit(&root, &cache, &slang, false, 1);
    let status = legacy.preparation_with_context("prepare with lower file limit")?;
    assert_eq!(status["cached"], false);
    assert_eq!(
        status["warning"],
        "the project has 2 files (limit 1): elaboration may take longer than usual"
    );
    let original = legacy.query(&root, 0);
    assert_eq!(original["warning"], status["warning"]);
    drop(legacy);

    let snapshot = fs::read(&cache)?;
    let reopened = service.prepare(&root, &cache, &root.join("missing-slang"), false);
    let status = reopened.preparation_with_context("reopen without slang")?;
    assert_eq!(status["cached"], true);
    assert_eq!(status["stale"], false);
    assert_eq!(status["warning"], Value::Null);
    let answer = reopened.query(&root, 0);
    assert_eq!(answer["warning"], Value::Null);
    assert_eq!(answer["roots"], original["roots"]);
    assert_eq!(fs::read(&cache)?, snapshot);
    Ok(())
}

// Recreate a pre-counter snapshot inside the unchanged VDTRACE2 envelope.
fn remove_saved_instance_count(path: &Path) -> std::io::Result<Vec<u8>> {
    let saved = fs::read(path)?;
    assert_eq!(&saved[..8], b"VDTRACE2");
    let header_len = 32;
    let metadata_len_bytes = saved
        .get(8..16)
        .and_then(<[u8]>::first_chunk)
        .ok_or_else(|| std::io::Error::other("saved trace lacks the metadata length field"))?;
    let metadata_len =
        usize::try_from(u64::from_le_bytes(*metadata_len_bytes)).map_err(std::io::Error::other)?;
    let payload = header_len + metadata_len;
    let mut metadata: Value = serde_json::from_slice(&saved[header_len..payload])?;
    let object = metadata
        .as_object_mut()
        .ok_or_else(|| std::io::Error::other("saved trace metadata is not a JSON object"))?;
    assert!(object.remove("instance_count").is_some());
    let metadata = serde_json::to_vec(&metadata)?;

    let mut legacy = saved[..header_len].to_vec();
    let new_metadata_len = u64::try_from(metadata.len()).map_err(std::io::Error::other)?;
    legacy[8..16].copy_from_slice(&new_metadata_len.to_le_bytes());
    legacy.extend(metadata);
    legacy.extend_from_slice(&saved[payload..saved.len() - 8]);
    let checksum = legacy.iter().fold(0xcbf2_9ce4_8422_2325u64, |hash, &byte| {
        (hash ^ u64::from(byte)).wrapping_mul(0x0100_0000_01b3)
    });
    legacy.extend(checksum.to_le_bytes());
    fs::write(path, &legacy)?;
    Ok(legacy)
}

#[cfg(unix)]
#[test]
fn legacy_trace_keeps_its_fast_path_until_explicit_refresh() -> std::io::Result<()> {
    use std::os::unix::fs::PermissionsExt as _;

    let _worker = serial_trace_test();
    let space = tempfile::tempdir()?;
    let root = space.path().canonicalize()?;
    let cache = root.join("state/trace.v1");
    let slang = std::env::var_os("VEDIT_SLANG").map_or_else(
        || PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../build/slang/out/slang"),
        PathBuf::from,
    );
    fs::write(
        root.join("top.sv"),
        "module top(input wire a);\n  wire traced;\n  leaf u0(a, traced);\n  empty spare [0:10000] ();\nendmodule\n",
    )?;
    fs::write(
        root.join("leaf.sv"),
        "module leaf(input wire a, output wire q); assign q = a; endmodule\nmodule empty; endmodule\n",
    )?;
    let service = Service::new();
    let old_file_warning =
        "the project has 2 files (limit 1): elaboration may take longer than usual";
    let instance_warning =
        "the design has 10003 instances (limit 10000): signal trace indexing may take longer than usual";
    let original = service.prepare_with_file_limit(&root, &cache, &slang, false, 1);
    let status =
        original.preparation_with_context("prepare original trace with lower file limit")?;
    assert_eq!(status["warning"], old_file_warning);
    let roots = original.query(&root, 0)["roots"].clone();
    assert_eq!(roots[0]["children"][0]["from"], "top.u0.q");
    drop(original);

    let failed_compiler = Path::new("/bin/false");
    let counted = service.prepare(&root, &cache, failed_compiler, false);
    let status = counted.preparation_with_context("reopen trace with saved instance count")?;
    assert_eq!(status["cached"], true);
    assert_eq!(status["warning"], instance_warning);
    assert_eq!(counted.query(&root, 0)["warning"], instance_warning);
    drop(counted);

    let legacy = remove_saved_instance_count(&cache)?;
    let same_limit = service.prepare_with_file_limit(&root, &cache, failed_compiler, false, 1);
    let status = same_limit.preparation_with_context("reopen legacy trace with same file limit")?;
    assert_eq!(status["cached"], true);
    assert_eq!(status["stale"], false);
    assert_eq!(status["warning"], old_file_warning);
    assert_eq!(fs::read(&cache)?, legacy);
    drop(same_limit);

    let compiler_probe = root.join("slang-probe");
    let invocation = root.join("slang-invoked");
    fs::write(
        &compiler_probe,
        "#!/bin/sh\n: > \"${0%/*}/slang-invoked\"\nexit 81\n",
    )?;
    fs::set_permissions(&compiler_probe, fs::Permissions::from_mode(0o700))?;
    let refresh_notice =
        "Refresh the project to check the instance count for this saved signal trace.";
    let cached = service.prepare(&root, &cache, &compiler_probe, false);
    let status = cached.preparation_with_context("reopen legacy trace with default file limit")?;
    assert_eq!(status["cached"], true);
    assert_eq!(status["stale"], false);
    assert_eq!(status["replacementError"], Value::Null);
    assert_eq!(status["warning"], refresh_notice);
    let answer = cached.query(&root, 0);
    assert_eq!(answer["warning"], refresh_notice);
    assert_eq!(answer["roots"], roots);
    assert_eq!(fs::read(&cache)?, legacy);
    drop(cached);

    let leaf = root.join("leaf.sv");
    fs::write(
        &leaf,
        format!("{}\n// Saved source changed.\n", fs::read_to_string(&leaf)?),
    )?;
    let stale = service.prepare(&root, &cache, &compiler_probe, false);
    let status = stale.preparation_with_context("reopen legacy trace after saved source change")?;
    assert_eq!(status["cached"], true);
    assert_eq!(status["stale"], true);
    assert_eq!(status["replacementError"], Value::Null);
    assert_eq!(status["warning"], refresh_notice);
    assert_eq!(stale.query(&root, 0)["roots"], roots);
    assert_eq!(fs::read(&cache)?, legacy);
    assert!(!invocation.exists(), "reopening should not invoke slang");
    drop(stale);

    let rebuilt = service.prepare(&root, &cache, &slang, true);
    let status = rebuilt.preparation_with_context("explicitly refresh legacy trace")?;
    assert_eq!(status["cached"], false);
    assert_eq!(status["stale"], false);
    assert_eq!(status["warning"], instance_warning);
    assert_eq!(rebuilt.query(&root, 0)["roots"], roots);
    drop(rebuilt);

    let migrated = fs::read(&cache)?;
    let reopened = service.prepare(&root, &cache, failed_compiler, false);
    let status = reopened.preparation_with_context("reopen refreshed trace without slang")?;
    assert_eq!(status["cached"], true);
    assert_eq!(status["stale"], false);
    assert_eq!(status["warning"], instance_warning);
    let answer = reopened.query(&root, 0);
    assert_eq!(answer["warning"], instance_warning);
    assert_eq!(answer["roots"], roots);
    assert_eq!(fs::read(&cache)?, migrated);
    println!("legacy trace reopened without Slang; explicit refresh recovered: {instance_warning}");
    Ok(())
}

#[test]
fn saved_trace_round_trips_refreshes_and_survives_failed_replacement() -> std::io::Result<()> {
    let _worker = serial_trace_test();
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
