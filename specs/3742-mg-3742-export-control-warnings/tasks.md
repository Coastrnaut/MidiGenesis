# Tasks: MG-3742 export summarises unplayed authored controls; --strict-warnings and a chart lint

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested by the spec (SC-001..SC-004): one CTest script, `cli.chart_control_warnings`.

## Phase 1: Setup

- [ ] T001 Confirm the five reader codes and their wording in src/mgl/chart_diagnose.cpp and include/midigenesis/mgl/chart_check.h

## Phase 2: Foundational

- [ ] T002 Add `isUnplayedControlCode(code)` and `unplayedControls(diags)` (the five codes in the fixed order `chart.control.outside`, `chart.control.ramp_past_end`, `chart.velocity.not_carried`, `chart.velocity.rest_only`, `chart.mark.short_ignored`; warnings only) to include/midigenesis/mgl/chart_check.h and src/mgl/chart_diagnose.cpp (Qt-free)

## Phase 3: User Story 1 - summary line (P1)

- [ ] T003 [US1] In src/cli/main.cpp cmdChartMidiExport count printed warning lines (reader warnings + problem lines of severity warning + tolerated errors) and print `midi-export: warnings=<W> unplayed_controls=<U>[ (<code>=<n> ...)]` on standard output after a successful write; `--reader-check` output unchanged

## Phase 4: User Story 2 - --strict-warnings (P2)

- [ ] T004 [US2] In src/cli/main.cpp add the `strict-warnings` flag to the midi-export option table and the argument-count check; refuse with exit 5 and `error: --strict-warnings: <W> warning(s), <U> unplayed authored control(s); nothing written` before any file is written (also with `--reader-check`)

## Phase 5: User Story 3 - chart lint (P2)

- [ ] T005 [US3] In src/cli/chart_identity_cli.cpp add `chart lint FILE --dialect funk|industrial [--json]`: text lines `<code> line <N>: <message>` then `lint: unplayed_controls=<U>`; JSON schema `mg.chart.lint/1` with source_sha256, unplayed_controls and findings sorted by line then code order; exit 0/5/2/3/4 per contracts/cli.md

## Phase 6: Tests and polish

- [ ] T006 Write tests/cli/chart_control_warnings.cmake (planted chart with 20 dips after the last note of their pattern, and a clean chart) covering SC-001..SC-004 and register `cli.chart_control_warnings` in tests/cli/CMakeLists.txt
- [ ] T007 Add `--strict-warnings` and `chart lint` to the usage text in src/cli/main.cpp
- [ ] T008 Build midigenesis and run `cli.chart_control_warnings` plus the chart CLI tests (`^cli\.chart`, `^mcp\.chart_cli_parity`)

## Dependencies

T001 → T002 → T003 → T004; T005 needs T002; T006 needs T003-T005; T007 any time; T008 last.
Parallel: T005 and T003/T004 touch different files. MVP: User Story 1 (T001-T003).
