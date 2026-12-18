# Tasks: A song counts as model-written when every role that asks the model was answered

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/q11-rule2.md](contracts/q11-rule2.md)

## Phase 1: User Story 1 - A clean model run is recorded as model-written (P1)

**Independent test**: `test_real_validation_role_outcomes`

- [X] T001 [US1] Declare `offlineByDesignRoles()` and `allRolesModelWritten(const std::vector<mg::orch::RoleOutcome>&)`
  in tests/tools/real_validation.h and define them in tests/tools/real_validation.cpp: true iff at least one outcome,
  no outcome fell back, and every outcome has source "model" except outcomes of listed roles with source "offline",
  calls 0 and fallback false (data-model)
- [X] T002 [US1] In the MG-1141 block of tests/tools/real_validation.cpp use the function for `allModel`, and write
  `generation.roles_offline_by_design` and `generation.model_written_rule` = 2
- [X] T003 [US1] In tests/qt/test_real_validation_role_outcomes.cpp add the two generation keys to the new-key set and
  a pure test of `allRolesModelWritten`: clean with an offline revision specialist (true), a listed role with calls or
  a fallback (false), an unlisted offline role (false), a mock source (false), no outcomes (false); register nothing new
  (same test binary)

## Phase 2: User Story 2 - Q11 reaches the same verdict on its own (P1)

**Independent test**: `oracle.q11_planted`

- [X] T004 [P] [US2] In tests/oracles/q11/main.cpp read `generation.model_written_rule`: absent = MG-1141 rule; 2 =
  require `generation.roles_offline_by_design` (array of strings) and skip outcomes of listed roles with source
  offline, calls 0 and no fallback; any other value fails "record: unknown model_written_rule <n>"; update
  tests/oracles/q11/PROTOCOL.md
- [X] T005 [P] [US2] Add planted cases under tests/oracles/q11/cases/: rule2_clean (pass), rule2_unlisted_offline
  (fail naming the role), rule2_listed_with_calls (fail naming the role), rule2_missing_list (fail), rule2_unknown_rule
  (fail), each with result.json and wire.jsonl, and their lines in cases/expected.txt

## Phase 3: Polish

- [X] T006 Build through the build token; run `test_real_validation_role_outcomes`, `oracle.q11_planted` and the
  product guards (`ctest --preset agent-ninja-product`)
- [X] T007 Add MG-3475 to C:/GIT/MidiGenesis-tmp/f-programme/record-pm.md with a regex checked by `ctest -N`

## Dependencies

T001 then T002 then T003. T004 and T005 are independent of Phase 1. T006 after all; T007 last.

## Run record (2026-12-18, slot-4)

- Targeted: `evidence.r7_selfcheck`, `test_real_validation_role_outcomes`, `oracle.q11_planted`: 3 of 3 passed.
- Product guards (`ctest --preset agent-ninja-product`): 2393 of 2394 passed. The one failure, `governance.interface_index`,
  reports 3 stale index rows (cli `midigenesis chart-write`, schemas `mg.cli_usage_reading/1` and `mg.factory.ask/1`).
  This branch touches none of them, so the stale rows come from base 6e8dba723.
