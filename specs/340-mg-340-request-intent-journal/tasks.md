---

description: "Task list for MG-340 Request intent journal"
---

# Tasks: MG-340 Request intent journal

**Input**: specs/340-mg-340-request-intent-journal/ (plan.md, spec.md, data-model.md, contracts/intent-journal.md)
**Tests**: Requested (test-first; child-process kills required by the acceptance gate).

## Phase 1: Setup

- [X] T001 Register `core.workspace_intent_standalone` (tests/core_standalone/workspace_intent_check.cpp) in tests/CMakeLists.txt
- [X] T002 Add source S556 (IETF Idempotency-Key draft -09) to the register and research-review inventory; write docs/round3/research/mg-340-request-intent-journal.md

## Phase 2: Foundational (schema)

- [X] T003 Write src/workspace/schema/0005_request_journal.sql exactly per data-model.md (`request_journal` STRICT: attempt_id PK REFERENCES attempts; billable IN (0, 1); request_digest length 64 lowercase hex; retry_of REFERENCES attempts, <> attempt_id, indexed; dispatched_at NULL or length 24; response_state IN ('none','incomplete','complete') DEFAULT 'none'; resolution NULL or IN ('send','retry','abandon'); resolved_by NULL or length 1..32; created_at/updated_at length 24; `PRAGMA user_version = 5`)
- [X] T004 Update tests first: tests/core_standalone/workspace_schema_check.cpp (migrations {1,5}, pins, concatenated DDL validates, planMigrations(1) = [5], planMigrations(6) newer), tests/scripts/test_workspace_schema.py and test_workspace_sqlite_oracle.py (user_version 5, recorded migrations 1 and 5 with their hashes, request_journal table), tests/workspace_qt/test_workspace_sqlite.cpp (in-place upgrade of a v1 file)
- [X] T005 Embed 0005 in cmake/MidiGenesisWorkspaceSchema.cmake; add it to `migrations()` with its pinned SHA-256 in src/workspace/schema.cpp; `kSchemaVersion = 5` in include/midigenesis/workspace/schema.h; adapter `migrate()` verifies recorded migrations by version and count = migrations().size() in src/workspace_qt/sqlite_store.cpp

## Phase 3: User Story 1 - Nothing is sent that was not first written down (P1) - MVP

**Independent test**: sender never called without a committed intent and dispatch mark.

- [X] T006 [P] [US1] tests/core_standalone/workspace_intent_check.cpp: recordIntent rows (attempt intent + reservation, journal entry, attempt.intent event); invalid digest/negative reservation/missing task refused; read-only refused; failNextCommitForTest -> no intent; failed SaveTracker -> ws.journal.persistence; dispatch() calls the sender exactly once after beginDispatch committed; dispatch of a non-intent attempt and dispatch after an injected commit failure never call the sender; DispatchPermit carries attempt and digest; a sender that fails after the mark leaves the attempt dispatched
- [X] T007 Red-phase log .autonomy/evidence/MG-340/red-phase.log
- [X] T008 [US1] Journal entry records in the store port (include/midigenesis/workspace/store.h) for memory (src/workspace/store.cpp) and SQLite (src/workspace_qt/sqlite_store.cpp)
- [X] T009 [US1] RequestJournal::recordIntent, beginDispatch, dispatch, setSaveTracker, DispatchPermit in include/midigenesis/workspace/request_journal.h and src/workspace/request_journal.cpp

## Phase 4: User Story 2 - Restarting never sends twice (P1)

**Independent test**: kill after intent, after dispatch mark, after send; request-log counts unchanged by reopen + recovery.

- [X] T010 [P] [US2] tests/tools/workspace_crash_child.cpp scenarios `intent-committed`, `dispatch-marked`, `after-send` (stand-in sender appends the attempt id to `<db>.requests.log`, flushed)
- [X] T011 [P] [US2] tests/workspace_qt/test_workspace_crash.cpp: three kill tests; intent stays intent after recover and is dispatchable exactly once; dispatched attempts become uncertain and every re-dispatch is refused; request-log line counts unchanged by reopen/recover

## Phase 5: User Story 3 - Budget reservations survive restart (P2)

- [X] T012 [P] [US3] Budget tests in workspace_intent_check.cpp (counting rules per state, limit refusal ws.journal.budget) and in test_workspace_crash.cpp (budgetUsage equal before kill and after reopen)
- [X] T013 [US3] RequestJournal::budgetUsage and limit check in src/workspace/request_journal.cpp (store reader `attemptsForSession`)

## Phase 6: Polish

- [X] T014 Release build, targeted + workspace ctest, core-only build + ctest; logs and README in .autonomy/evidence/MG-340/; merge note for 0002-0004 in the README
- [X] T015 research_check, research_review_check, workspace_access_check

## Dependencies

T003 -> T004 -> T005 (schema first); T006/T010/T011/T012 tests before T008/T009/T013; T007 after the tests compile.

## Implementation strategy

MVP = schema + US1. Optional real validation (not automated): a live provider request with a kill around dispatch is
not performed (offline rules; provider wiring is later work).
