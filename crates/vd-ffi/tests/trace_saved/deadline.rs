use super::{serial_trace_test, Job, Service};
use serde_json::Value;
use std::ffi::CStr;
use std::fs;
use std::io;
use std::os::unix::fs::{symlink, PermissionsExt};
use std::path::{Path, PathBuf};
use std::time::{Duration, Instant};
use vd_ffi::capi::{VdError, VD_ERROR_MESSAGE_CAPACITY, VD_STATUS_FAILED};
use vd_ffi::service::vd_service_error;

fn project(root: &Path) -> io::Result<()> {
    fs::write(
        root.join("leaf.sv"),
        include_str!("../../../../tests/fixtures/signal_trace/leaf.sv"),
    )?;
    fs::write(
        root.join("top.sv"),
        include_str!("../../../../tests/fixtures/signal_trace/top.sv"),
    )
}

fn tool(root: &Path, script: &str) -> io::Result<PathBuf> {
    let path = root.join("slang-wrapper");
    fs::write(&path, script)?;
    fs::set_permissions(&path, fs::Permissions::from_mode(0o700))?;
    Ok(path)
}

fn error(service: &Service) -> String {
    let mut error = VdError {
        code: 0,
        message: [0; VD_ERROR_MESSAGE_CAPACITY],
    };
    // SAFETY: the live service writes one error with a NUL-terminated message.
    unsafe {
        assert_eq!(vd_service_error(service.0, &mut error), 1);
        CStr::from_ptr(error.message.as_ptr())
            .to_string_lossy()
            .into_owned()
    }
}

fn wait_for_trace(job: &Job<'_>, root: &Path, saved: bool, budget: Duration) -> Result<Value, i32> {
    if saved {
        job.preparation_within(budget)?;
    }
    job.query_within(root, 0, budget)
}

#[test]
#[ignore = "runs two real 31-second compiler delays"]
fn default_traces_can_finish_after_thirty_seconds() -> io::Result<()> {
    let _worker = serial_trace_test();
    let space = tempfile::tempdir()?;
    let root = space.path().canonicalize()?;
    project(&root)?;
    let cache = root.join("saved.v1");
    let slang = std::env::var_os("VEDIT_SLANG").map_or_else(
        || PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../build/slang/out/slang"),
        PathBuf::from,
    );
    symlink(slang.canonicalize()?, root.join("actual-slang"))?;
    let wrapper = tool(
        &root,
        "#!/bin/sh\nsleep 31 >/dev/null 2>&1\nexec \"${0%/*}/actual-slang\" \"$@\"\n",
    )?;
    let service = Service::new();
    for saved in [Some((cache.as_path(), true)), None] {
        let name = if saved.is_some() { "saved" } else { "legacy" };
        let started = Instant::now();
        let job = service.start(&root, &wrapper, saved, 0, 0);
        let answer = wait_for_trace(&job, &root, saved.is_some(), Duration::from_secs(60))
            .unwrap_or_else(|status| {
                panic!(
                    "{name} trace failed after {:.3} seconds with status {status}: {}",
                    started.elapsed().as_secs_f64(),
                    error(&service),
                )
            });
        assert_eq!(answer["roots"][0]["children"][0]["from"], "top.u0.q");
        assert!(started.elapsed() > Duration::from_secs(30));
        eprintln!(
            "{name} trace returned its driver after {:.3} seconds",
            started.elapsed().as_secs_f64()
        );
    }
    assert!(cache.is_file());
    Ok(())
}

#[test]
fn traces_honor_explicit_budgets_and_release_reaps_the_compiler() -> io::Result<()> {
    let _worker = serial_trace_test();
    let space = tempfile::tempdir()?;
    let root = space.path().canonicalize()?;
    project(&root)?;
    let cache = root.join("saved.v1");
    let wrapper = tool(
        &root,
        "#!/bin/sh\nprintf '%s\\n' \"$$\" > slang.pid\nexec sleep 120\n",
    )?;
    let service = Service::new();
    for saved in [Some((cache.as_path(), true)), None] {
        let job = service.start(&root, &wrapper, saved, 150, 0);
        let status = wait_for_trace(&job, &root, saved.is_some(), Duration::from_secs(5));
        assert_eq!(status, Err(VD_STATUS_FAILED));
        let diagnostic = error(&service);
        assert!(
            diagnostic.contains("timed out at 0.15 seconds (150 ms)"),
            "{diagnostic}"
        );
        eprintln!(
            "{} trace: {diagnostic}",
            if saved.is_some() { "saved" } else { "legacy" }
        );
    }
    let marker = root.join("slang.pid");
    fs::remove_file(&marker)?;
    let job = service.start(&root, &wrapper, Some((&cache, true)), 0, 0);
    let until = Instant::now() + Duration::from_secs(5);
    let pid = loop {
        if let Ok(contents) = fs::read_to_string(&marker) {
            if let Ok(pid) = contents.trim().parse::<u32>() {
                break pid;
            }
        }
        assert!(Instant::now() < until, "Slang did not start");
        std::thread::sleep(Duration::from_millis(1));
    };
    let process = PathBuf::from(format!("/proc/{pid}"));
    assert!(process.exists(), "Slang must still be running at release");
    let released = Instant::now();
    drop(job);
    while process.exists() {
        assert!(
            released.elapsed() < Duration::from_secs(5),
            "Slang survived release"
        );
        std::thread::sleep(Duration::from_millis(1));
    }
    assert!(!cache.exists());
    eprintln!(
        "released default saved trace reaped its compiler in {:.3} seconds",
        released.elapsed().as_secs_f64()
    );
    Ok(())
}
