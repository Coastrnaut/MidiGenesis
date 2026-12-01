# Tasks: MG-376 Session integration gate

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/session-gate.md, quickstart.md
**Tests**: required (this feature is a gate).

## Phase 1: Setup

- [X] T001 Register `core.session_gate_standalone` (tests/CMakeLists.txt, mg_core, every preset) and `test_session_gate_sqlite` (mg_workspace_qt block)
- [X] T002 Header include/midigenesis/orchestration/session_gate.h as in contracts/session-gate.md with a red-phase stub src/orchestration/session_gate.cpp

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/session_gate_scenario.h: per mode (guided on main, collaborative and autonomous on a draft) the crash state of data-model.md using tests/core_standalone/session_mode_fixture.h; `open()` / `restart()` callbacks
- [X] T004 [P] Write tests/core_standalone/session_gate_check.cpp (memory store; restart = new services on the same store) and tests/workspace_qt/test_session_gate_sqlite.cpp (real file; close and reopen)
- [X] T005 Build and record the red phase in .autonomy/evidence/MG-376/red-phase.log

## Phase 3: User Story 1 - resume after crash (P1)

- [X] T006 [US1] Implement sessionFingerprint and requestCensus in src/orchestration/session_gate.cpp
- [X] T007 [US1] Scenario: after reopen, recoverAfterRestart then journal recover: bass@s02 uncertain, bass@s03 interrupted (collab/auto: bass@s01 interrupted), session interrupted; task ids and keys equal; main and target hashes equal; census attempts unchanged, dispatched 0; second recovery changes nothing; one pending decision

## Phase 4: User Story 2 - provider switch (P1)

- [X] T008 [US2] Scenario: person resumes the session; switch bass@s03 to profile pp_0011223344556677 (agent refused, invalid id refused, both without change); assignment version 2; interrupted -> queued; MG-341 abandon of the unknown request with keepTaskStatus, uncertain -> queued; census attempts unchanged

## Phase 5: User Story 3 - manual edit, no stale overwrite (P1)

- [X] T009 [US3] Scenario: person edits the target; guided: approval of the bass@s01 result refused, main == edit; collab/auto: bass@s01 resumed to running and its result staged -> held, draft == edit, main unchanged; final restart: fingerprint identical to the one before it

## Phase 6: Polish

- [X] T010 [P] Research note docs/round3/research/mg-376-session-integration-gate.md (reused sources, no new source)
- [X] T011 Release build + ctest (`session_gate|guided|collaborative|autonomous|pause_resume|cancellation|retry_policy`), Qt-free core build + ctest; logs in .autonomy/evidence/MG-376/
- [X] T012 Commit the feature set

## Dependencies

Setup -> Foundational -> US1 -> US2 -> US3 -> Polish (one scenario, run in order).

## Phase 7: Convergence

- [X] T013 Refuse a provider switch of the uncertain bass@s02 (non-reassignable state, orch.assign.state) without change in tests/core_standalone/session_gate_scenario.h per Spec Edge Cases, FR-005 (partial)
- [X] T014 Assert the abandoned dispatched request is cancelled with its dispatch time kept (it keeps counting as possibly charged) and the census shows one cancelled attempt in tests/core_standalone/session_gate_scenario.h per US2/AC2 (partial)
