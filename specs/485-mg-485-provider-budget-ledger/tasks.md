# Tasks: MG-485 Provider budget ledger

**Input**: specs/485-mg-485-provider-budget-ledger/ (plan, spec, data-model, contracts/provider-budget.md, research)
**Tests**: required (constitution V), written first.

## Phase 1: Setup

- [X] T001 Confirm the workspace store/queue (MG-322..324), MG-176 budget and MG-482 factory are on the branch; mg_core globs src/workspace/*.cpp

## Phase 2: Foundational (tests first)

- [X] T002 Write src/workspace/schema/0002_provider_budget.sql per data-model.md ("PRAGMA user_version = 2"; STRICT; `bdg_`/`pat_` 40-character ids; "max_* INTEGER >= 0"; "currency 1..8"; "session_label 1..64 bytes"; "role 1..32"; "model <= 128 bytes"; "failure_code <= 64"; state IN the seven states; RESTRICT FKs with indexes; unique partial session index and unique (parent_id, role)); embed it in cmake/MidiGenesisWorkspaceSchema.cmake; pin it in src/workspace/schema.cpp; kSchemaVersion 2 in include/midigenesis/workspace/schema.h
- [X] T003 Add IdKind Budget ("bdg") and ProviderAttempt ("pat") in include/midigenesis/workspace/ids.h and src/workspace/ids.cpp
- [X] T004 Declare ProviderBudgetRecord, ProviderAttemptRecord and the port methods (providerBudget, sessionBudget, roleBudgets, providerAttempt, providerAttempts, openProviderAttempts, insertProviderBudget, insertProviderAttempt, updateProviderAttempt) in include/midigenesis/workspace/store.h
- [X] T005 Declare the ledger, ports and decorator in include/midigenesis/workspace/provider_budget.h per contracts/provider-budget.md
- [X] T006 [P] Write tests/core_standalone/provider_budget_check.cpp (in-memory store + writer queue: 8 threads x 4N reservations admit exactly N; role limit binds; cost unknown refused under a cost limit; charging table; overrun; double settle; recover; read-only and failed commit send nothing; decorator with a counting mock provider)
- [X] T007 [P] Write tests/workspace_qt/test_provider_budget_sqlite.cpp (real file: restart retains attempts/totals; recovery marks uncertain; two store handles on two threads cannot overspend; version-1 database upgrades to 2)
- [X] T008 Update multi-migration expectations in tests/core_standalone/workspace_schema_check.cpp, tests/scripts/test_workspace_schema.py, tests/scripts/test_workspace_sqlite_oracle.py, tests/workspace_qt/test_workspace_sqlite.cpp
- [X] T009 Register core.provider_budget_standalone and test_provider_budget_sqlite in tests/CMakeLists.txt; record the red phase in .autonomy/evidence/MG-485/red-phase-build.log

## Phase 3: User Story 1 - limit holds under parallel work (P1)

- [X] T010 [US1] Implement the memory-store records and port methods in src/workspace/store.cpp
- [X] T011 [US1] Implement ProviderBudgetLedger openSession/setRoleBudget/reserve/usage and DirectBudgetPort/QueuedBudgetPort in src/workspace/provider_budget.cpp

## Phase 4: User Story 2 - usage survives restart (P1)

- [X] T012 [US2] Implement the SQL records and port methods in src/workspace_qt/sqlite_store.cpp (bound parameters only)
- [X] T013 [US2] Implement recoverInterrupted in src/workspace/provider_budget.cpp

## Phase 5: User Story 3 - honest accounting (P2)

- [X] T014 [US3] Implement markDispatched/settle and the charging table in src/workspace/provider_budget.cpp
- [X] T015 [US3] Implement PersistentBudgetProvider in src/workspace/provider_budget.cpp
- [X] T016 [US3] Add the optional persistent_budget layer to include/midigenesis/qt/provider_factory.h and src/qt/provider_factory.cpp; test in tests/qt/test_provider_factory.cpp (layer order; refusal leaves the mock adapter uncalled)

## Phase 6: Polish

- [X] T017 Register sources S530, S531 in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/mg-485-provider-budget-ledger.md; add a section to docs/guides/provider-operations.md; run python -I scripts/research_check.py
- [X] T018 Build Release -j 16, targeted ctest, core-only build and ctest, architecture/workspace-access checks; logs to .autonomy/evidence/MG-485/
- [X] T019 Commit MG-485 scoped (no ledger edits)

## Dependencies

T001 -> T002..T005 -> T006/T007 [P] -> T008 -> T009 (red) -> T010 -> T011 -> T012 -> T013 -> T014 -> T015 -> T016 -> T017 -> T018 -> T019.

## Implementation strategy

MVP = US1 (in-memory admission under concurrency). US2 adds durability on SQLite; US3 completes settlement and
provider integration.
