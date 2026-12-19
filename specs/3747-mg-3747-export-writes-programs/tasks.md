# Tasks: MG-3747 exported MIDI carries the chart's SOUND programs

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested (SC-001..SC-004): `cli.chart_sound_programs`; existing `mcp.chart_cli_parity`.

## Phase 1: Setup

- [X] T001 Pin the pre-feature MIDI hash of a planted chart without SOUND lines (and of the same chart under the opt-out) for tests/cli/chart_sound_programs.cmake, built with the unchanged binary

## Phase 2: Foundational

- [X] T002 Add `ChartDocument::soundPrograms` (target lane code or KIT -> program 0..127 and line; last line wins), `ExpandOptions::soundPrograms` (default false) and `BuiltLane::programSource` ("", "lane", "sound", "kit") to include/midigenesis/mgl/chart.h
- [X] T003 Keep the program and line of each SOUND line with a program in Reader::doSound, src/mgl/chart_reader.cpp (validation and warnings unchanged)

## Phase 3: User Story 1 - programs in the exported MIDI (P1)

- [X] T004 [US1] In the Builder (src/mgl/chart_expand.cpp), with options.soundPrograms, set each lane's program by the precedence LANE > own SOUND > SOUND KIT (dialect drum lanes only) and drop the CHART 3 "warning: SOUND writes nothing" problem of each applied line
- [X] T005 [US1] In src/cli/main.cpp cmdChartMidiExport set options.soundPrograms unless `--no-program-changes` or `--reader-check`; print `programs: <track>=<p>; ...` and one `warning chart.sound.shared_channel: ...` per shared channel on standard error (counted as warnings); append ` programs=<n>` to the summary line
- [X] T006 [P] [US1] In src/mcp/tools/mgl_tools.cpp chart.export_midi set options.soundPrograms = true (schemas unchanged)

## Phase 4: User Story 2 - opt out (P2)

- [X] T007 [US2] Accept `--no-program-changes` on the chart path of midi-export (argument count) and print `programs: none written (--no-program-changes)` and ` programs=off`

## Phase 5: User Story 3 - charts without SOUND unchanged (P1)

- [X] T008 [US3] Write tests/cli/chart_sound_programs.cmake (AC-1 track Program Change parse, AC-2 opt-out, AC-3 pinned hashes, KIT, LANE precedence, shared-channel warning) and register `cli.chart_sound_programs` in tests/cli/CMakeLists.txt

## Phase 6: Polish

- [X] T009 Update the midi-export usage line in src/cli/main.cpp with `[--no-program-changes]`
- [X] T012 [US2] Lead decision after the targeted tests: SOUND programs on request (`--sound-programs` in src/cli/main.cpp; MCP keeps the default bytes in src/mcp/tools/mgl_tools.cpp); tests/cli/chart_sound_programs.cmake follows; spec, contract, plan and quickstart updated
- [X] T011 [US1] Accept a reference with SOUND programs in `suggest --reference-midi` (src/cli/suggest.cpp verifyPair; scored as the program-free export, FR-008); keep the recorded program-free references of tests/cli/chart_bytes_mg3527.cmake and tests/cli/chart_diagnostics.cmake with `--no-program-changes`
- [X] T010 Build midigenesis and mg_core_tests; run `cli.chart_sound_programs`, `^cli\.chart`, `mcp.chart_cli_parity`, `^mgl\.chart` and the factory reprove tests

## Dependencies

T001 before T002 (pins taken on the unchanged binary); T002 → T003 → T004 → T005/T006 → T007 → T008 → T009 → T010.
MVP: US1 + US3.
