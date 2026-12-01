# Tasks: MG-462 Offline fallback choice

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/offline-fallback.md, quickstart.md
**Tests**: required (constitution V, test-first; red log before implementation).

## Phase 1: Setup

- [X] T001 Create tests/composer_controls.cmake (Qt-free composer control checks, included from tests/CMakeLists.txt after performance.cmake) and register `core.offline_fallback` (offline_fallback_check, mg_core, PASS_REGULAR_EXPRESSION "offline_fallback_check: OK")
- [X] T002 Add the header skeleton include/midigenesis/orchestration/offline_fallback.h exactly as in contracts/offline-fallback.md with a stub src/orchestration/offline_fallback.cpp returning empty lists / `orch.fallback.missing`

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/offline_fallback_check.cpp (memory store, session_mode_fixture): seed a collaborative session; mark one remote task failed, one interrupted, one uncertain with an unknown request, one queued task matched by a rate-limit pause, one pause with no matching task, one offline task failed, one task of a cancelled session; store a candidate for the failed task
- [X] T004 Run the build and record the failing check in .autonomy/evidence/MG-462/red-phase.log

## Phase 3: User Story 1 - explicit offline continuation (P1)

**Independent test**: offers listed read-only; choice reassigns to offline and resolves the matched pause; candidates unchanged.

- [X] T005 [US1] Assert offer matrix in tests/core_standalone/offline_fallback_check.cpp (FR-001, FR-002, FR-010): failed/interrupted/uncertain/paused tasks offered with sources; offline and cancelled-session tasks not offered; pause-only offer present; every label equals kOfflineFallbackLabel; consequence says no request is sent and candidates are kept
- [X] T006 [US1] Assert listing writes 0 events and calls the counting mock 0 times (FR-003, SC-002)
- [X] T007 [US1] Implement offlineFallbackOffers in src/orchestration/offline_fallback.cpp (sessions active/paused; statuses queued, ready, failed, interrupted, uncertain; profile != "offline"; pause match on role and provider profile; ordering per data-model.md)
- [X] T008 [US1] Implement OfflineFallback::chooseOffline (re-derive, look up key, ResumeRouter::switchProvider to kOfflineProfile, then ProviderPauseLog::resolve ContinueOffline per pause, skip ws.pause.resolved) (FR-005, FR-011)
- [X] T009 [US1] Assert candidate fingerprint (listCandidates + record/result hashes, proposals, decisions) identical before/after the choice, assignment version + 1 with actor user and reason "resume: continue offline", pause no longer pending (FR-007, SC-003)

## Phase 4: User Story 2 - no silent cloud fallback (P1)

- [X] T010 [US2] Assert agent and system actors are refused with orch.fallback.not_permitted and write nothing (FR-004, SC-004)
- [X] T011 [US2] Assert every offer's target() is "offline", an unknown key is refused with orch.fallback.missing, and a pause-only choice resolves only that pause (SC-001)

## Phase 5: User Story 3 - uncertain requests first (P2)

- [X] T012 [US3] Assert the task with an unknown request is offered blocked with a reason; chooseOffline refused orch.fallback.blocked; journal attempt still pending and never resent (FR-006)
- [X] T013 [US3] Implement blocked detection (pending decisions unknown/response_incomplete, loops decision_needed, task status uncertain)

## Phase 6: User Story 4 - composer panel (P2)

- [X] T014 [US4] Write tests/gui/test_offline_fallback_panel.cpp over a real SQLite workspace: rows text, blocked rows prefixed "Blocked:", choice acts on selected row only, "Not now" writes nothing, status text, accessible names, tab order, store reopened shows the offline assignment (FR-008, FR-009, SC-005)
- [X] T015 [US4] Implement src/gui/offline_fallback_panel.{h,cpp} (store source function, list, details, buttons, status)
- [X] T016 [US4] Add the panel as the "Offline fallback" tab of composerTabs in src/gui/studio_shell.cpp with the document workspace store

## Phase 7: Polish

- [X] T017 [P] Write docs/round3/research/offline-fallback-choice.md and add S830 to docs/research/sources.json and docs/research/source-register.md; run python -I scripts/research_check.py
- [X] T018 Release build, targeted ctest, core-only build and core ctest; save logs under .autonomy/evidence/MG-462/
- [X] T019 Commit the feature (scoped, no attribution trailer)

## Dependencies

T001-T002 -> T003-T004 (red) -> US1 (T005-T009) -> US2, US3 (independent of each other) -> US4 -> Polish.
Parallel: T017 with any phase; T014 can be written while T007/T008 are implemented.

## Real validation (optional, separate)

None needed: the feature sends nothing. A real-provider failure followed by an offline choice is owner-optional and
not part of this gate.

## Phase 8: Convergence

- [X] T020 Add a read-only workspace case to tests/gui/test_offline_fallback_panel.cpp (offers listed, Continue offline refused with ws.store.read_only, nothing written) per spec Edge Cases (partial)
