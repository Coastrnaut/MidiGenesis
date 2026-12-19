# Tasks: Exit codes (MG-3749)

**Input**: `specs/3749-mg-3749-cli-exit-codes/`
**Tests**: requested by AC-1..AC-3: one CLI test script.

## Phase 1: Setup

- [ ] T001 List the current exit code of each listed command for an unknown option, an unknown lane and `analyze --weights nosuch` with the slot binary (record in the commit message)

## Phase 2: Foundational

- [ ] T002 Add `chartRefusalCode(code)` in src/cli/main.cpp returning 2 for "chart.extract.request, chart.extract.lane, chart.extract.policy, chart.extract.section, chart.replace.lane, chart.lock.lane, chart.lock.selector" and 5 otherwise

## Phase 3: User Story 1 - one code per class (P1)

- [ ] T003 [US1] Use `chartRefusalCode` for refusals in `cmdChartExtract`, the `--lane` extract of `cmdChartWrite` (chart-morph) and `cmdChartReplace` in src/cli/main.cpp; the chart-morph lane refusal keeps its bracketed code
- [ ] T004 [US1] In `cmdAnalyze` (src/cli/main.cpp) fail with 2 naming the value when an explicit `--weights` has no profile; keep the automatic choice unchanged
- [ ] T005 [US1] Make the unknown-lane refusal of chart-extract list the dialect's lane codes (src/cli/main.cpp, from the dialect table)
- [ ] T006 [US1] Add the exit-code line to `usage()` and update the file header comment in src/cli/main.cpp

## Phase 4: Tests

- [ ] T007 Write tests/cli/exit_codes.cmake (AC-1: `--nosuch` on chart-extract, chart-write, chart-morph, chart-replace, chart, occurrences, analyze exits 2; AC-2: CLAV section 1 straddle exits 5 with chart.extract.straddle; AC-3: analyze --weights nosuch exits 2 naming nosuch; chart-extract and chart-morph --lane NOPE exit 2 listing CLAV) and register `cli.exit_codes` in tests/cli/CMakeLists.txt
- [ ] T008 Build `midigenesis` and run `ctest -R "cli\.(exit_codes|chart_write|chart_replace|chart_lead_title|chart_midi_analysis)|mcp\.chart_cli_parity"`

## Dependencies

T001 -> T002 -> T003..T006 (same file, sequential) -> T007 -> T008.

## Implementation Strategy

Single increment; MVP is T002-T004 with the test.
