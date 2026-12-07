use std::{env, fs, io, path::PathBuf};
use vd_deeplint::{build_catalog, CatalogOptions};

#[test]
fn filelist_catalog_keeps_an_instantiated_child_with_a_file_local_guard() -> io::Result<()> {
    let root = PathBuf::from(env::var_os("VEDIT_QA_FIXTURE").expect("fixture"));
    let files = fs::read_to_string(root.join("sources.f"))?
        .lines()
        .map(|line| root.join(line))
        .collect::<Vec<_>>();
    let catalog = build_catalog(
        &files,
        &CatalogOptions {
            slang_binary: env::var_os("VEDIT_SLANG").map(PathBuf::from),
            ..CatalogOptions::default()
        },
    );
    assert!(catalog.failure.is_none(), "{:?}", catalog.failure);
    let names: Vec<_> = catalog.modules.iter().map(|module| module.name.as_str()).collect();
    println!("modules={names:?}");
    assert_eq!(names, ["child", "top"]);
    Ok(())
}
