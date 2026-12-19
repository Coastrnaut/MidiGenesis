# Tasks: the chart writer never writes a zero-length note silently

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/zero-length-diagnostic.md
**Tests**: requested (SC-001: mgl.chart_zero_length_diagnostic).

## Phase 1: Setup

- [X] T001 [P] Register mg_test_program `chart_zero_length_check` and CTest `mgl.chart_zero_length_diagnostic` (PASS_REGULAR_EXPRESSION "chart_zero_length_check: OK") in tests/mgl/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add the expand rule (message contains " zero-length notes written (") -> `chart.write.zero_length_note`, Warning, to kExpand in src/mgl/chart_codes.cpp

## Phase 3: User Story 1 - a zero-length note is named (P1)

- [X] T003 [US1] In Builder::build (src/mgl/chart_expand.cpp) count each lane's verbatim notes of length 0 and remark "lane NAME: N zero-length notes written (note-on and note-off on the same tick), first at tick T"
- [X] T004 [US1] tests/mgl/chart_zero_length_check.cpp: one zero-length TAKE note gives one warning with the code, lane, count 1 and tick; three give count 3; a clean chart gives none and identical SMF bytes to a build without the check (bytes of the zero-length chart compared to the pre-change writer's rank-4 note-off order)

## Phase 4: User Story 2 - census (P1)

- [X] T005 [US2] Export the v1 400 charts with the branch binary into MidiGenesis-tmp and count written zero-length notes and diagnostics (counts only, combined §9 rerun record)

## Phase 5: Polish

- [X] T006 Build mg_core_tests and midigenesis through the build token; run mgl.chart_zero_length_diagnostic, core.chart_empty_take, cli.chart_import; list any moved golden in spec notes (AC-3)

## Dependencies

T002 -> T003 -> T004; T001 any time; T005 after T006.

## Implementation notes

- 2026-12-19 (owner decision 309: the CHART correctness fixes merge to main without MG-3724; branch
  fix/chart-correctness-3716): MG-3726's code (8fe1fd9993, reverted on feat/mg-3716-3718-v4-gates) is restored here.
- T006: mgl.chart_zero_length_diagnostic first failed because its three-note TAKE listed same-key notes out of time
  order, which the reader refuses; the fixture now uses three keys (out of time order, first tick 240). It, core.chart_empty_take
  and cli.chart_import pass. No golden or fixture moved (AC-3).
- T005: the census ran on its own, not in the combined section 9 rerun (that rerun carried the MG-3724 v2 rules, which
  stay off main). Record: MidiGenesis-tmp/mg3726-census-3990d86402/census.md. v1 400 = fidelity-run/set-a; 384 export (196 funk, 188 industrial
  dialect), 16 compile in neither; zero-length notes written 0, chart.write.zero_length_note diagnostics 0, TAKE lines 0.
