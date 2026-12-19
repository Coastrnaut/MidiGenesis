# Tasks: instrument range bounds and role mapping for the range check

**Input**: Design documents from `specs/3722-mg-3722-instrument-range-bounds/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/target-lanes.md

**Tests**: requested by the spec (SC-002: analysis.range_bounds_program, cli.target_lanes).

## Phase 1: Setup

- [X] T001 [P] Register CTest `analysis.range_bounds_program` (mg_core_tests `v4_target_check range_bounds`, PASS_REGULAR_EXPRESSION "v4_target_check range_bounds: OK") in tests/analysis/CMakeLists.txt
- [X] T002 [P] Register CTest `cli.target_lanes` (writes a planted MIDI with `midigenesis` and runs `target lanes --json`, checking family and agreement fields) in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Add `RangeFamily {family, open, low, high}`, `rangeFamilyFor(int program, bool industrialLead)` and `LaneReport` (name, program, role, family, open, low, high, notes, out_of_range, margin, role_agrees, diagnostic) with `laneReports(const SongInput&, const Rules&)` to include/midigenesis/analysis/v4_target.h
- [X] T004 Implement the program table of spec FR-002 ("open means no bound (every MIDI pitch 0..127 is in range)") and the industrial-lead rule in src/analysis/v4_target_faults.cpp

## Phase 3: User Story 1 - real basses, guitars and synths are not out of range (P1)

- [X] T005 [US1] Replace the catalogue lookup in `rangeBounds` (src/analysis/v4_target_faults.cpp) with `rangeFamilyFor` of the program after the rules-lane program override; drums never checked; tuning ignored
- [X] T006 [US1] Case `range_bounds` in tests/analysis/v4_target_check.cpp: bass 23/67 in, 22/68 out; guitar 35/88 in, 34/89 out; industrial lead 91 in, 92 out, non-lead guitar 91 out; synth bass 38 and pad 89 at 0 and 127 in; piano program 0 at 21/108 in

## Phase 4: User Story 2 - the program decides, not the role word (P1)

- [X] T007 [US2] Role agreement (FR-004 mapping) and the role diagnostic appended to range fault details whose margin exceeds 12 in src/analysis/v4_target_faults.cpp
- [X] T008 [US2] In case `range_bounds`: a rules lane with role winds and program 33 playing 30 has no fault (AC-4); tenor sax 66 at 45 in; a margin of 13 carries the role diagnostic, 12 does not

## Phase 5: User Story 3 - census and before/after (P2)

- [X] T009 [US3] `midigenesis target lanes FILE --rules R [--dialect D] [--json]` (schema mg.target.lanes/1, writes nothing, exit 0/2/3) in src/cli/target_cli.cpp, and its usage line in docs/cli/README.md
- [X] T010 [US3] Census of the 165 v1 parents with `target lanes` (counts only) and the v1 165 before/after in the combined §9 report (MidiGenesis-tmp/chart2/s9-remedy-<sha>.md)

## Phase 6: Polish

- [X] T011 Build `mg_core_tests` and `midigenesis` through the build token; run analysis.range_bounds_program, cli.target_lanes, analysis.fault_*, cli.fault_check, cli.target_*; version any moved golden in spec Readers

## Dependencies

T003 → T004 → T005 → T006; T007 after T005; T008 after T007; T009 after T003; T010 after T011; T001, T002 parallel.

## Implementation strategy

MVP = US1 (bounds); US2 adds the role diagnostic; US3 the census command and the rerun record.

## Phase 7: Convergence

- [X] T012 Record in spec.md Readers that the targeted tests moved no golden or fixture (only new tests analysis.range_bounds_program and cli.target_lanes were added) per FR-006 (partial)

## Notes

- 2026-12-19, owner decision 309: this feature merges to main without MG-3724. T010's census and v1 165 before/after in s9-remedy-caa5967027 do not depend on the v2 rules (census: 165 files, 1549 lanes, 0 role disagreements, 0 out of range; locked-rules v1 165 identical to the lock); the v2-rules rows of that record belong to MG-3724.
