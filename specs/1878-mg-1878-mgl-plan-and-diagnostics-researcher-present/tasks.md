# Tasks: Brief adherence by constraint load (MG-1878)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/adherence-load.md
**Tests**: requested (FR-007, SC-001..003).

## Phase 1: Setup

- [x] T001 Declare `kAdherenceLoadSchema = "midigenesis.adherence_load/1"` and `Json adherenceByConstraintLoadJson(const std::vector<Json>& reports)` in include/midigenesis/analysis/brief_adherence.h

## Phase 2: Foundational

- [x] T002 Re-run `cmake --preset windows-msvc-ninja` (through msvc_env) so the new source and test are picked up (src glob, tests/adherence.cmake)

## Phase 3: User Story 1 - adherence per number of simultaneous constraints (P1)

**Goal**: one row per load with songs, given, passed, songs_all_passed and the rate.
**Independent test**: `ctest -R cap_0352` prints `adherence_load_check: OK`.

- [x] T003 [P] [US1] Write tests/core_standalone/adherence_load_check.cpp: reports from adherenceInstrumentJson of authored MGL plans with authored targets of 1, 2 and 3 given fields; expect 3 rows with hand-counted given/passed, "rate (null when given 0)", a load-0 row, a score_vs_plan-only report, skipped non-report inputs, the note, byte-identical second run, and a planted single-row report that the row check rejects
- [x] T004 [US1] Register `backlog.cap_0352.ac01_show_brief_adherence_constraint_load` in tests/adherence.cmake (PASS_REGULAR_EXPRESSION "adherence_load_check: OK", TIMEOUT 300) and add its sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops it
- [x] T005 [US1] Implement src/analysis/adherence/adherence_load.cpp: load from `plan_vs_brief` when it is an object, else `score_vs_plan`; a field counts as given when `given` is true and passed when `pass` is also true; rows ascending by load; rate passed/given rounded to 6 decimals, null when given is 0; load 0 never counts as all passed; skipped indices for schema other than `midigenesis.adherence_instrument/1`; per-song {index, part, load, passed}; totals; descriptive note

## Phase 4: Polish

- [x] T006 Build `mg_core_tests` through the build token at -j 5 and run the targeted tests (`cap_0352|adherence`) plus `^governance\.(interface_index|r6_test_honesty)$`
- [x] T007 Regenerate the interface index for the new schema literal (MODE=write, then MODE=check reports 0 defects)
- [x] T008 Record evidence/run.md (regex, results, planted fault) and delete RESUME.md

## Dependencies

T001 -> T005; T003, T004 -> T006; T002 before T006; T006 -> T007 -> T008. T003 and T005 touch different files ([P]).

## Implementation strategy

MVP is US1 (the only story); deliver it in one increment.
