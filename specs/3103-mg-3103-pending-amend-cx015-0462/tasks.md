# Tasks: Every turn of a model-arm cell keeps its full diagnostic list (MG-3103)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/turns.md

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/3103-mg-3103-pending-amend-cx015-0462/

## Phase 2: Tests first

- [X] T002 [US1] [US2] Write tests/evolution/turns_full_check.cpp (program bench_turns_full_check): a scripted mock whose first answer has more than 100 errors and whose second is valid (turn 1 list length == count > 100; repair message still 20 lines); two invalid answers (each list == count); the five planted faults on a written report (cut first-turn list, cut repair-turn list, missing middle turn, out-of-order numbering, wrong kind) each refused with `bench.turns_incomplete`; an unchanged report and a report without turns read back
- [X] T003 Register core.bench_turns_full_diagnostics in tests/evolution/CMakeLists.txt (PASS_REGULAR_EXPRESSION "bench_turns_full_check: OK", TIMEOUT 120) (honesty: covered by the existing `test-runners` entry for mg_core_tests.exe, no new entry)

## Phase 3: User Story 1 - full lists (P1)

- [X] T004 [US1] In src/evolution/comparative_benchmark.cpp give the turn record the uncut error list ("list length MUST equal the turn's diagnostic count"); the repair message keeps its first 20; remove kMaxTurnDiagnostics and update the TurnRecord comment in include/midigenesis/evolution/comparative_benchmark.h

## Phase 4: User Story 2 - refusal (P1)

- [X] T005 [US2] Add `turnRecordDefects(const Cell&)` (rules 1-5 of data-model.md) to include/midigenesis/evolution/comparative_benchmark.h and src/evolution/comparative_benchmark.cpp; `reportFromJson` returns `bench.turns_incomplete` with the first defect

## Phase 5: Polish

- [X] T006 Build mg_core_tests; run `^core\.bench_(turns_full|cell_turn)_diagnostics$` and `^governance\.(interface_index|r6_test_honesty)$` through the test token (passed: 4 of 4); core.* tests are kept by the core filter, so no core-step-dropped row; delete RESUME.md

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006.
