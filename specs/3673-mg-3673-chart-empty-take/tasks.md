# Tasks: Chart write explicit empty TAKE (MG-3673)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/empty-take.md, quickstart.md
**Tests**: requested by the spec (AC-3: round trip and planted tests; MCP and CLI parity rows).

## Phase 1: Setup

- [X] T001 Register the new core check `chart_empty_take_check` as test `core.chart_empty_take` (PASS_REGULAR_EXPRESSION "chart_empty_take_check: OK") in tests/mgl/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add `bool empty = false;` to `LaneTake` in include/midigenesis/mgl/chart.h (true only for `TAKE LANE preserve [order ...] empty`; then `notes` is empty and `preserveEdges` is true)

## Phase 3: User Story 3 - Version gate in the reader (P1)

**Independent test**: the empty form reads under CHART 3 and is refused under CHART 2 and with no CHART line.

- [X] T003 [US3] Parse `empty` after the optional order clause in src/mgl/chart_reader.cpp: accepted only with `preserve`, only when the chart declares CHART 3 or later, and only with no note groups after it; otherwise a read error naming CHART 3
- [X] T004 [US3] Reader cases (CHART 3 accepted with and without an order clause; CHART 2, no CHART line, no preserve and trailing groups refused) in tests/mgl/chart_empty_take_check.cpp

## Phase 4: User Story 1 - Silence a lane in one section (P1)

**Independent test**: extract a section in preserve mode, write with `empty: true`, check the line, `removed`, `emptied`, locked notes and byte-identical MIDI elsewhere.

- [X] T005 [US1] Accept `empty` in the chart-write request in src/mgl/chart_writer.cpp: skip the 1..4096 note check only when `empty` is true; write `TAKE LANE preserve [order ...] empty`; return `emptied` (`{index (from 1), start, duration, pitch, velocity}` in extraction order) and `note_count` 0
- [X] T006 [US1] Round trip in tests/mgl/chart_empty_take_check.cpp: a synthetic CHART 3 chart with a note crossing into the emptied section; written line, removal report, locked note kept, other lanes and sections unchanged, rebuild identical, re-extraction refused with `chart.extract.notes`, and a protection record (MG-3619) whose spans cover the removed notes
- [X] T007 [US1] Accept `empty` and an empty `notes` list in the MCP `chart.write` schema and return `emptied`; remove `empty` from `chart.morph` in src/mcp/tools/mgl_tools.cpp
- [X] T008 [US1] Add `--empty` to `chart-write` (sets `empty: true` and replaces the request's notes with `[]`; exit 2 together with `--notes-from-midi` or an `empty` field in the request) in src/cli/main.cpp
- [X] T009 [US1] CLI parity script tests/cli/chart_empty_take.cmake, registered in tests/cli/CMakeLists.txt as `cli.chart_empty_take`

## Phase 5: User Story 2 - Accidental empty writes are still refused (P1)

- [X] T010 [US2] Refusal codes in src/mgl/chart_writer.cpp: `chart.write.empty` (notes given, no preserve, no source), `chart.write.version` (base not CHART 3 or later), and unchanged `chart.write.notes` without `empty`
- [X] T011 [US2] Planted refusal cases in tests/mgl/chart_empty_take_check.cpp, including a protection record whose spans miss a removed note (`chart.write.unauthorised`)

## Phase 6: Polish

- [X] T012 [P] Document `--empty` and the grammar line in docs/cli/README.md
- [X] T013 Build and run the targeted tests (`core.chart_empty_take`, `mcp.chart_write`, `core.chart_protection`, `core.chart_format3`, `core.chart_lossless`, `cli.chart_empty_take`, `cli.usage_exit_code`, `cli.help`) and record the results

## Dependencies

T001 and T002 come first. T003 is needed before T005 (the writer compiles the new line). T005 is needed before T006 through T011. T012 can run at any time.

## Parallel opportunities

T007, T008 and T012 touch different files and can run together after T005.

## Implementation strategy

The MVP is US3 plus US1 (reader and writer). US2 refusals land in the same writer edit.

## Phase 7: Convergence

- [X] T014 Test that an empty write replaces a section's existing ordered preserve TAKE line and keeps its order clause (`TAKE BASS preserve order N ... empty`) in tests/mgl/chart_empty_take_check.cpp per FR-005 and Edge Cases (partial)
