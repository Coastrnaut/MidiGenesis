# Tasks: v4 target check range gate is parent-relative

**Input**: Design documents from `specs/3721-mg-3721-v4-range-parent-relative/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/range-gate.md

**Tests**: requested by the spec (SC-001: analysis.fault_range_parent_relative).

## Phase 1: Setup

- [X] T001 Register CTest `analysis.fault_range_parent_relative` (mg_core_tests `v4_target_check range_parent`, PASS_REGULAR_EXPRESSION "v4_target_check range_parent: OK") in tests/analysis/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add `struct LaneRange { int notes = 0; int margin = 0; }` and `std::optional<std::map<std::string, LaneRange>> rangeByLane(const SongInput&, const Rules&)` (nullopt when range is not configured; "tracks sharing a name are summed", margin "semitones past the bound the note breaks") to include/midigenesis/analysis/v4_target.h
- [X] T003 Implement `rangeByLane` in src/analysis/v4_target_faults.cpp with the same bounds lookup as `rangeFaults` (shared helper, drums skipped)

## Phase 3: User Story 1 - an edit of an out-of-range parent is judged on what it changes (P1)

**Independent test**: planted parent with one bass note below range; children: keys-only edit (pass), one added out-of-range note (fail), margin widened from 2 to 4 (fail).

- [X] T004 [US1] In src/analysis/v4_target.cpp `parentRows`, add the range row: fail iff some lane has v4 notes > v1 notes or v4 margin > v1 margin; detail list `{lane, v1_notes, v4_notes, v1_margin, v4_margin, kind}` with kind added|widened; not_measured when range is not configured
- [X] T005 [US1] In src/analysis/v4_target.cpp `songRows`, fill range and parse only when the parent rows did not set them (v1 row and `target score` stay absolute)
- [X] T006 [US1] Write case `range_parent` in tests/analysis/v4_target_check.cpp: AC-1 (pass, v1 row still fails with count 1), AC-2 (fail, lane named), AC-3 (fail, margins 2 and 4), removed fault passes, `editGates` gives the same row, and `faults.counts.range` of v4 unchanged

## Phase 4: User Story 2 - scores and single-song reports do not move (P1)

- [X] T007 [US2] In the `range_parent` case, assert `scoreTarget` of the parent reports range fail with the absolute count and the same CHART as before (gate 0) in tests/analysis/v4_target_check.cpp
- [X] T008 [US2] Record AC-4 / SC-002 in the combined §9 rerun record (MidiGenesis-tmp/chart2/s9-remedy-<sha>.md): v1 165 scored on the branch build compared with lock/v1-check-songs.json, and the before/after of all branch changes

## Phase 5: Polish

- [X] T009 Build `mg_core_tests` and `midigenesis` through the build token and run `analysis.fault_range_parent_relative`, `analysis.fault_*` and `cli.fault_check`

## Dependencies

T001, T002 → T003 → T004 → T005 → T006 → T007 → T009; T008 after the branch binary exists (combined rerun).

## Parallel opportunities

T001 and T002 touch different files.

## Implementation strategy

MVP = US1 (T001-T006); US2 adds the score guard and the rerun record.

## Notes

- 2026-12-19, owner decision 309: this feature merges to main without MG-3724. T008's record (s9-remedy-caa5967027) holds the v1 165 scored on the branch binary with the locked rules ("after, remedy binary, locked RnB": identical to lock/v1-check.json, 165 of 165); its v2-rules rows belong to MG-3724 and are not part of this feature's evidence.
