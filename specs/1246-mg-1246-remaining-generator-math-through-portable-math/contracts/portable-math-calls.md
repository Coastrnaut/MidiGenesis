# Contract: `mg_repo_check portable-math-calls`

`mg_repo_check portable-math-calls [--root DIR] [--files FILE]` scans `src/generators/**` and
`src/orchestration/specialists/**` (`.cpp`, `.h`). Comments are ignored. A direct call is `sin|cos|tan|log|log2|log10|sqrt`
followed by optional spaces and `(`, preceded by `std::`, `::` or a character that is not a letter, digit, `_` or `.`,
and not qualified by `pmath::`. Each is reported `DEFECT <file>:<line> direct <name>( call; use mg::pmath::<name>`
(exit 1); none gives `portable math calls: OK files=<n>` (exit 0); an unreadable file exits 2. `--self-test` runs the
planted cases (clean file passes; one `std::sin(` fails naming file and line; `pmath::sin(`, `sinc(`, comments and
`x.log(` pass; bare `sqrt(` fails).

# Contract: `regression.x8_contour_wave_census`

`cmake -DMG=<midigenesis> -DTABLE=<tsv> -DWORK=<dir> -P tests/cmake/x8_contour_wave_census.cmake`; write
mode `-DWRITE=<tsv> -DREASON=<text>`. Pass line `x8_contour_wave_census: OK 9 outputs`; any differing, missing or extra
row prints `MISMATCH|MISSING|EXTRA <preset> <seed>...` and fails with `x8_contour_wave_census: <n> defect(s) over 9 outputs`.

`exp` and `pow` are not checked (out of scope for MG-1246; spec Edge Cases and Assumptions).
