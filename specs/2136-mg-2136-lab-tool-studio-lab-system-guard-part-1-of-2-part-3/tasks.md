# Tasks: Fuzzed plans against the validator's rules and locks (MG-2136)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/plan-lock-fuzz.md

## Phase 1: Foundational

- [X] T001 In tests/core_standalone/plan_lock_fuzz_check.cpp, write the base plan and build the locked base song (locked section A, locked track BASS, one locked LEAD note, locked chord 0) from its strict compile (FR-001)

## Phase 2: User Story 1 - no fuzzed plan slips past a lock (P1)

- [X] T002 [US1] Add the seeded line mutator (8 kinds + identity, 240 plans) and the grammar-generated plans (runGrammarFuzz valid only, k = 1, stability off, maxCases 60) in tests/core_standalone/plan_lock_fuzz_check.cpp (FR-002)
- [X] T003 [US1] Add the independent check (load, validateSemantics errors, strict no-base compile vs locked section, track and chord) and the campaign loop with a replaceable validator, counts, findings and the refused-clean list in tests/core_standalone/plan_lock_fuzz_check.cpp (FR-003..FR-006)
- [X] T004 [US1] Assert SC-001..SC-003: product run 0 findings, every lock kind refused, an acceptance; planted run (checkPlan without base for generated plans) findings > 0, all generated; identical case lists for one seed; print the contract lines
- [X] T005 [US1] Register program mgl_plan_lock_fuzz_core_check and test backlog.cap_0511c.ac01_fuzz_plans_against_validator_locks (TIMEOUT 900) in tests/core/CMakeLists.txt; add the sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 3: Polish

- [X] T006 Build mg_core_tests, run the test (check SC-004 time) and the governance checks; record results in quickstart.md

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 (one file; no parallel work). MVP = all.

## Phase 4: Convergence

- [X] T007 Print the campaign counts per plan kind (each mutation kind, identity and generated) and per verdict (accepted, refused) in tests/core_standalone/plan_lock_fuzz_check.cpp per FR-005 (partial)
