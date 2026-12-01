# Tasks: MG-537 Accessible alerts

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/alerts.md](contracts/alerts.md)
**Tests**: required (test-first). Optional real validation (Narrator hears the alerts) is MG-540, owner pending.

## Phase 1: Setup

- [X] T001 Write tests/gui/test_accessible_alerts.cpp (classifier table; repeat suppression; history cap 20 with static_assert; save failure on a real workspace via the statement hook; provider refusal; approvals from an offline session; focus unchanged; status text) and mark it RUN_SERIAL in tests/CMakeLists.txt
- [X] T002 Red phase: build `test_accessible_alerts` before `accessible_alerts.h` exists; save .autonomy/evidence/MG-537/red-phase.log

## Phase 2: User Story 1 - Save failures (P1)

- [X] T003 [US1] Add src/gui/accessible_alerts.h/.cpp: AlertKind, AlertLevel, Alert, kAlertHistory = 20, AlertCenter (post with repeat suppression, history, status text, announcement or NameChanged fallback; never focus), onSaveBadge
- [X] T004 [US1] MainWindow: create the centre (source: status bar; status text: status bar message), connect StudioDocument::saveStateChanged, `alertCenter()` accessor

## Phase 3: User Stories 2 and 3 - Provider errors and approvals (P1)

- [X] T005 [US2] composerAlertLevel classifier and onComposerStatus in src/gui/accessible_alerts.cpp
- [X] T006 [US3] MainWindow: connect ComposerSessionService::updated with the count of approvable proposal rows

## Phase 4: Polish

- [X] T007 [P] docs/round3/ux/keyboard.md paragraph on alerts; docs/round3/research/mg-537-accessible-alerts.md; source S714
- [X] T008 Release build; ctest test_accessible_alerts, test_studio_autosave, test_composer_session, test_playback_accessibility, test_accessible_naming, test_studio, ux.*; logs in .autonomy/evidence/MG-537/

## Requirement map

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T003, T004 |
| FR-002 | T001, T005, T006 |
| FR-003 | T001, T005, T006 |
| FR-004, FR-005 | T001, T003 |
| NFR-001, NFR-002 | T008 |

## Phase 5: Convergence

- [X] T009 Record in docs/round3/research/mg-537-accessible-alerts.md why composer_session.{h,cpp} gained `providerNotice()` and why "Offline: no provider is configured" is also assertive (the person asked for a provider and did not get one) per plan: coordination, contract (unrequested)
