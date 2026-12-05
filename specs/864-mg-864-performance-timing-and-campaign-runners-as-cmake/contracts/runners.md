# Contract: the three CMake runners (MG-864)

All run as `cmake [-D<OPTION>=<value> ...] -P cmake/<runner>.cmake` from any folder; relative paths resolve against
the repository root (build timing: against `SOURCE_ROOT`). No network, no download, no shell.

## cmake/perf_gate.cmake

Options: `QUICK` (OFF), `OUT` (.autonomy/evidence/MG-551), `ONLY` (comma list of report keys: studio, frame,
interaction, scale, memory, startup), `BUILD` (build/windows-msvc/Release), `MANIFEST`, `QT_BIN`, `STAMP`.
Exit: 0 gate ok; 1 regressions or missing metrics (run exit); 2 the check rejects gate.json, usage error, unreadable
manifest, or the run folder exists.
Last line: `gate folder: <dir> (run exit <a>, check exit <b>)`.

## cmake/build_timing.cmake

Options: `PRESET` (windows-msvc | windows-msvc-core), `BINARY_DIR`, `LABEL`, `OUT_DIR` (required); `STEPS`, `JOBS`
(8), `SOURCE_ROOT`, `CONFIG` (Release | Debug), `TARGET`, `CONFIGURE_ARGS` (CMake list), `TEST_TOUCH_FILE`,
`CORE_TOUCH_FILE`, `HEADER_TOUCH_FILE`, `STEP_TIMEOUT` (14400).
Exit: 0 all steps ok; 1 a step failed (report written); 2 refused before any step.
Per step one console line `<step> exit=<c> <s> s`; last line `wrote <OUT_DIR>/<LABEL>.json (projects=<n> autogen=<n>)`.

## cmake/campaign.cmake

Options: `CONFIG`, `DIR` (required), `MAX_JOBS` (-1), `RESUME` (OFF), `EXE`, `OUT_DIR` (.), `LABEL` (campaign),
`TIMEOUT` (86400).
Exit: the campaign's exit code; 1 stopped at the timeout; 2 refused (no DIR, no CONFIG without RESUME, no program).
Last lines: `measurement summary: <path>` and `wall_s=<s> exit=<c>`.

## CTest

- `governance.r6_perf_runner_cmake`: pass expression `perf runners cmake: OK`, timeout 600 s, `RUN_SERIAL` not needed
  (own scratch folder).
- `governance.r6_repo_check_batch_parity`: unchanged, passes with the r6-288 record.
