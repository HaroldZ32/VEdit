use super::*;
use std::thread;

#[test]
fn ordered_merge_supports_parallel_and_nested_exact_visits() -> Result<(), String> {
    let cancel = AtomicBool::new(false);
    let mut builder = SpoolBuilder::new().map_err(|error| error.to_string())?;
    let temp_dir = builder.dir.path().to_owned();
    let runs = u8::try_from(disk::FAN_IN + 1).map_err(|error| error.to_string())?;
    for number in 0..runs {
        builder
            .push(b"z/middle", &[number], &cancel)
            .map_err(|err| err.user_message())?;
        builder
            .push(b"a/head", &[number], &cancel)
            .map_err(|err| err.user_message())?;
        builder
            .push(b"z/middle", &[number + 100], &cancel)
            .map_err(|err| err.user_message())?;
        builder.flush(&cancel).map_err(|err| err.user_message())?;
    }
    let spool = builder.finish(&cancel).map_err(|err| err.user_message())?;
    assert!(!temp_dir.exists());
    thread::scope(|scope| {
        let mut workers = Vec::new();
        for _ in 0..4 {
            workers.push(scope.spawn(|| {
                let mut middle = Vec::new();
                spool.visit(b"z/middle", |number| {
                    middle.push(number[0]);
                    spool.visit(b"a/head", |head| {
                        assert_eq!(head, [0]);
                        Ok(ControlFlow::Break(()))
                    })?;
                    Ok(ControlFlow::Continue(()))
                })?;
                let numbers = (0..runs).flat_map(|i| [i, i + 100]).collect::<Vec<_>>();
                assert_eq!(middle, numbers);
                spool.visit(b"a/missing", |_| panic!("nonexistent key was delivered"))
            }));
        }
        for worker in workers {
            worker
                .join()
                .map_err(|_| "a concurrent reader panicked".to_owned())?
                .map_err(|err| err.user_message())?;
        }
        Ok(())
    })
}

#[test]
fn an_unreadable_record_is_a_query_error() -> Result<(), String> {
    let cancel = AtomicBool::new(false);
    let mut builder = SpoolBuilder::new().map_err(|err| err.to_string())?;
    builder
        .push(b"one", b"record", &cancel)
        .map_err(|err| err.user_message())?;
    let spool = builder.finish(&cancel).map_err(|err| err.user_message())?;
    spool.data.set_len(0).map_err(|err| err.to_string())?;
    assert!(matches!(
        spool.visit(b"one", |_| panic!("unreadable record was emitted")),
        Err(LintFailure::Io { .. })
    ));
    Ok(())
}

#[test]
fn budget_and_cancel_are_explicit_errors_and_discard_temporary_runs() -> Result<(), String> {
    let cancel = AtomicBool::new(false);
    let mut builder = SpoolBuilder::new().map_err(|err| err.to_string())?;
    let temp_dir = builder.dir.path().to_owned();
    builder
        .push(b"key", b"value", &cancel)
        .map_err(|err| err.user_message())?;
    builder.flush(&cancel).map_err(|err| err.user_message())?;
    builder.charged = DISK_BYTES;
    let over = builder.push(b"key", b"value", &cancel);
    assert!(
        matches!(over, Err(LintFailure::Io { message }) if message.contains("4 GiB disk index budget"))
    );
    assert!(matches!(
        builder.finish(&AtomicBool::new(true)),
        Err(LintFailure::Cancelled)
    ));
    assert!(!temp_dir.exists());
    Ok(())
}
