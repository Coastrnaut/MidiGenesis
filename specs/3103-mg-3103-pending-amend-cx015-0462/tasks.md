# Tasks: Every turn of a model-arm cell keeps its full diagnostic list (MG-3103)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/turns.md

## Phase 1: Setup

- [ ] T001 Write RESUME.md in specs/3103-mg-3103-pending-amend-cx015-0462/

## Phase 2: Tests first

- [ ] T002 [US1] [US2] Write tests/evolution/turns_full_check.cpp (program bench_turns_full_check): a scripted mock whose first answer has more than 100 errors and whose second is valid (turn 1 list length == count > 100; repair message still 20 lines); two invalid answers (each list == count); the five planted faults on a written report (cut first-turn list, cut repair-turn list, missing middle turn, out-of-order numbering, wrong kind) each refused with `bench.turns_incomplete`; an unchanged report and a report without turns read back
- [ ] T003 Register core.bench_turns_full_diagnostics in tests/evolution/CMakeLists.txt (PASS_REGULAR_EXPRESSION "bench_turns_full_check: OK", TIMEOUT 120) and add the honesty-reasons entry in tests/r6/end_user_paths/honesty-reasons.json

## Phase 3: User Story 1 - full lists (P1)

- [ ] T004 [US1] In src/evolution/comparative_benchmark.cpp give the turn record the uncut error list ("list length MUST equal the turn's diagnostic count"); the repair message keeps its first 20; remove kMaxTurnDiagnostics and update the TurnRecord comment in include/midigenesis/evolution/comparative_benchmark.h

## Phase 4: User Story 2 - refusal (P1)

- [ ] T005 [US2] Add `turnRecordDefects(const Cell&)` (rules 1-5 of data-model.md) to include/midigenesis/evolution/comparative_benchmark.h and src/evolution/comparative_benchmark.cpp; `reportFromJson` returns `bench.turns_incomplete` with the first defect

## Phase 5: Polish

- [ ] T006 Build mg_core_tests; run `^core\.bench_(turns_full|cell_turn)_diagnostics$` and `^governance\.(interface_index|r6_test_honesty)$` through the test token; add a core-step-dropped row only if the core filter drops the new test; delete RESUME.md

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006.
