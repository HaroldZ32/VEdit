# Editor column alignment

With a stored DejaVu Sans preference at 13 pt, equal-length `iiiii` and `WWWWW` identifiers ended at x=114 and x=174 in the Qt6 editor. After the fixed-pitch fallback, both ended at x=186 in both the primary and split views. The resolved font was DejaVu Sans Mono at the original 13 pt. An explicitly selected Liberation Mono at 15 pt retained its family and size and gave x=218 in both views.

Run `bash scripts/build-qt.sh` for the Qt6 product. The `vedit-edit-core-stored-proportional-font` CTest exercises the stored font regression. The clean and stored-proportional profiles each run 41 standalone checks over the primary view, a split with a live monospaced font and a split requiring a proportional-font fallback. Both profiles passed. The product selfcheck also passed with continuation alignment disabled in the user's settings. The [focused CTest output](geometry.log) records the profile results.

The desktop reference used VS Code 1.96.4 on Linux with the same SystemVerilog geometry fixture in plain text mode. Matching columns after `iiiii` and `WWWWW` had the same offset. The 245-character line scrolled horizontally by default. With wrapping enabled each continuation started at the original five-space indent. The measurements are in [review-vscode.log](review-vscode.log).
