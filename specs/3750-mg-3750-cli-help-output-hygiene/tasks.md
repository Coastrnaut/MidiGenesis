# Tasks: Consistent --help, quiet stderr, short stdout lines (MG-3750)

**Input**: `specs/3750-mg-3750-cli-help-output-hygiene/`
**Tests**: requested by AC-1..AC-3: one CLI test script.

## Phase 1: Setup

- [x] T001 Record the before state (stdout line lengths and stderr bytes of the planted runs) in research.md (done during plan)

## Phase 2: Foundational

- [x] T002 Split `usage()` in src/cli/main.cpp into `usageText()` (the text) and `usage()` (prints it, returns 2); add `commandUsage(cmd)` that returns `usage:` + the CMD lines and their six-space continuation lines + the `exit codes:` line

## Phase 3: User Story 1 - help per command (P1)

- [x] T003 [US1] In main() of src/cli/main.cpp: `midigenesis --help` / `-h` prints the general usage and exits 0; `parsed.help` prints `commandUsage(cmd)` on stdout and exits 0
- [x] T004 [US1] In src/cli/main.cpp set the current command for the listed commands (chart-extract, chart-write, chart-morph, chart-replace, chart, occurrences, midi-export, analyze); `usage()` called inside one prints `error: wrong or missing arguments for CMD` and the block on stderr and returns 2

## Phase 4: User Story 2 - quiet stderr (P2)

- [x] T005 [US2] Keep the planted extract, write, morph, replace and list runs free of stderr output (guarded by the test; no code change expected)

## Phase 5: User Story 3 - short stdout lines (P2)

- [x] T006 [US3] In src/cli/main.cpp print the results of cmdChartExtract, cmdChartReplace, cmdChartWrite (write, morph, `--catalog`) with `dump(2)`; with `--out` erase `source` and set `out` to the path

## Phase 6: Tests

- [x] T007 Write tests/cli/help_output.cmake (AC-1 block layout for the 8 listed commands; `--help` exit 0; wrong call stderr block exit 2; AC-2 empty stderr on the 5 runs; AC-3 longest stdout line <= 4096 and `out`/no `source` with `--out`) and register `cli.help_output` in tests/cli/CMakeLists.txt
- [x] T008 Build `midigenesis`; run `cli.help_output`, the cli chart_* and occurrence tests, `cli.exit_codes`, `cli.beat_feel`, `cli.generate_meter_duration` and `mcp.chart_cli_parity`

## Dependencies

T002 -> T003, T004, T006 (same file, in order) -> T007 -> T008.

## Implementation Strategy

US1 first (help), then US3; US2 is a guard only.
