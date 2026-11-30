# Tasks: MG-221 Composer session UI

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/panel-api.md, quickstart.md
**Tests**: required (test-first; failing build recorded before implementation; offscreen only).

## Phase 1: Setup

- [X] T001 Declare src/gui/composer_session.h per contracts/panel-api.md (`ComposerSessionPanel`, `ProviderAccess`, `ProviderSupplier`, `ConsentPrompter`, actions, observers, widget accessors, `sessionUpdated`) and `MainWindow::composerSession()` in src/gui/mainwindow.h (FR-001..FR-006)

## Phase 2: User Story 1 - Offline session (P1)

- [X] T002 [US1] Write failing tests in tests/gui/test_composer_session.cpp: `offlineJourneyFromPlan` (completed; tables equal the session; log and budget line; approve -> state sequence +1, document equals state score, undo available, applied; others re-staged or withdrawn; refusals), `briefJourney` (awaiting approval with only the lead plan row; approve -> session completes, document holds the plan's score), `rejectAndCancel` (reject leaves the document and history unchanged; cancel while awaiting plan approval -> cancelled, no analyst ran; missing plan refused) (FR-001..FR-003, FR-005, SC-001, SC-004)
- [X] T003 [US1] Write failing test `cancelWhileAwaitingPlan` in tests/unit/test_orch_coordination.cpp (brief session awaiting approval; cancel(); run() -> cancelled; no analyst start in the log; the plan stays pending) (FR-005)

## Phase 3: User Story 2 - Mock remote workflow (P1)

- [X] T004 [US2] Write failing tests `mockRemoteConsentDenied` (prompter returns None -> zero requests, offline mode, no grant) and `mockRemoteConsentGranted` (prompter returns Session -> 1..budget requests, usage equals count, mode labelled mock, log says "protocol test, not a real model", grant recorded; unavailable provider -> offline) in tests/gui/test_composer_session.cpp (FR-004, SC-001, SC-002)

## Phase 4: User Story 3 - Accessibility and dock (P2)

- [X] T005 [US3] Write failing tests `accessibleNames` (every button, combo, spin box, table, text view and the plan/budget labels have accessible names; provider box unticked) and `dockInStudio` (MainWindow constructed, never shown: dock `dockComposerSession` with accessible name; `composerSession()` offline by default) in tests/gui/test_composer_session.cpp (FR-006, SC-003)
- [X] T006 Record the failing build to .autonomy/evidence/MG-221/red-phase-build.log
- [X] T007 Implement src/gui/composer_session.cpp per spec Clarifications; add the dock, accessor, plan supplier, provider supplier and consent wiring in src/gui/mainwindow.cpp; move the cancellation check before the awaiting-approval branch in src/orchestration/coordinator.cpp

## Phase 5: Polish

- [X] T008 [P] Write docs/guides/composer-session.md and the MG-221 note in docs/research/round2-musical-intelligence.md
- [X] T009 Run the native checks and save .autonomy/evidence/MG-221/feature-check.log
- [X] T010 Commit `feat(mg-221): ...` without attribution trailers

## Dependencies

T001 -> T002..T005 -> T006 -> T007 -> T008..T010.

## Parallel opportunities

T008 alongside T009 preparation.

## Implementation strategy

MVP = US1 (offline journey with approvals); then the mock remote workflow, accessibility and the dock.

## Phase 6: Convergence

- [X] T011 Add test `staleApprovalAndUndo` in tests/gui/test_composer_session.cpp (a change approved outside the panel makes a staged row stale: approveRow is refused with the state's stale reason, the row is then re-staged or withdrawn by the refresh; a panel approval adds exactly one undo step: one undo restores the previous composition) per spec Edge Cases / SC-004 (partial)
