# Tasks: chart-replace errors name the cause; working request example (MG-3751)

**Input**: `specs/3751-mg-3751-chart-replace-errors/`
**Tests**: requested by AC-1 and AC-2: one CLI test script.

## Phase 1: Setup

- [ ] T001 Reproduce the four F#8 refusals on the planted funk chart with the slot binary and note the current messages (commit message)

## Phase 2: Foundational

- [ ] T002 Add a request position scanner `requestLine(text, path)` in src/cli/main.cpp: walks the JSON text (strings with escapes, objects, arrays) and returns the 1-based line where the value at a path such as `lanes[0].notes[57]` or `source_sha256` starts, or 0

## Phase 3: User Story 1 - errors say what to fix (P1)

- [ ] T003 [US1] In replaceChart (src/mgl/chart_writer.cpp): missing `source_sha256` -> "source_sha256: missing; set it to the SHA-256 of the parent chart: HEX"; different -> "source_sha256: the parent bytes (HEX) differ from source_sha256 (VALUE)"; unexpected field names the allowed fields
- [ ] T004 [US1] In replaceChart: note-shape, range, crossing and exceeds refusals start with the position `lanes[I].notes[J]` / `scopes[I].notes[J]` (index found by matching the row against the entry's notes, in entry units); the crossing refusal says a note crossing a section boundary must be one of the parent's crossing notes sent unchanged and lists the lane's unmatched parent crossing notes as {start, duration, pitch, velocity}; the missing refusal starts with `lanes[I].notes` and gives the missing note in that form
- [ ] T005 [US1] In cmdChartReplace (src/cli/main.cpp): `source` in the request -> exit 2 "REQUEST line N: source: remove it; --base supplies the parent chart"; any refusal whose message starts with a position gets the prefix "REQUEST line N: " when the position is in the request text

## Phase 4: User Story 2 - request example (P2)

- [ ] T006 [US2] Add continuation lines to the chart-replace usage in src/cli/main.cpp: the fields and an example `{"schema":"mg.chart.replace/1","dialect":"funk","source_sha256":"SHA","scopes":[{"lane":"BASS","section":3,"notes":NOTES}]}` with how to fill SHA and NOTES from chart-extract

## Phase 5: Tests

- [ ] T007 Write tests/cli/replace_errors.cmake (AC-1: the four F#8 requests; exit codes, field names, positions and request lines; AC-2: the help example filled from chart-extract exits 0) and register `cli.replace_errors` in tests/cli/CMakeLists.txt
- [ ] T008 Build `midigenesis`; run `cli.replace_errors`, `cli.chart_replace`, `cli.preview_fit`, `cli.help_output`, `mcp.chart_cli_parity` and the core chart tests (`core.chart`)

## Dependencies

T002 -> T005; T003, T004 (core) before T005; T006 independent; T007 after T005/T006; T008 last.

## Implementation Strategy

US1 first (messages), then the example.
