# Tasks: MG-2278 Extends MG-020 Project persistence

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/recovery-decline.md, quickstart.md
**Tests**: required (AC-1 names backlog.r8_005.ac01). Offscreen, scratch folders, no provider.

Feature regex: `^backlog\.r8_005\.ac01$|^test_recovery_decline_keeps$`
Regression regex: `test_recovery_journal_kept|test_studio_recovery|^backlog\.cap_0228\.`
Planted: `planted-decline-deletes`.

## Phase 1: Setup

- [ ] T001 Create tests/gui/test_recovery_decline_keeps.cpp (picked up by the `tests/gui/test_*.cpp` glob in tests/qt/CMakeLists.txt:440 as an mg_studio_tests program) with helpers copied from tests/gui/test_recovery_journal_kept.cpp: `opts()`, `crash()`, `bytes()`, and a timer `Answerer` that presses "no", "esc", "close" or clicks a named button; plus a workspace helper that makes a crashed session (as tests/gui/test_studio_recovery.cpp `crashedSession`) and hashes every file in the workspace folder

## Phase 2: User Story 1 - Saying "not now" to recovery never loses my unsaved work (P1)

**Goal**: every decline path keeps the journal or workspace. **Independent test**: backlog.r8_005.ac01.

- [ ] T002 [US1] Slot `classicDeclineKeeps`: for each of no, esc, close: crash, new MainWindow, answer, compare recovery.mgj bytes (unchanged), then a second MainWindow on the same folder reports a recovery offer (FR-001, FR-003)
- [ ] T003 [US1] Slot `workspaceDeclineKeeps`: MainWindow with `workspaceDir` and `workspaceRecoveryPrompt = true`; for each of the "Open read-only" button, Escape and the close button on the "Recover song" box: every workspace file hash unchanged after the window closes, and a second open asks again (Answerer count 1); regression: Export to a scratch .mgproj leaves every workspace file unchanged (Clarifications) (FR-002, FR-003)
- [ ] T004 [US1] Slot `onlyConfirmedDiscardRemoves`: Discard then confirm removes the journal; Discard then Escape keeps it; a confirmed Discard whose delete fails (journal opened without share-delete on Windows, read-only folder elsewhere) keeps the journal and the status line says so (FR-004, Edge Cases)
- [ ] T005 [US1] Slot `plantedDeclineDeletes`: `setRecoveryOfferDecider([]{ return JournalOffer::Discard; })` (MG-020's passed decline) on a crashed folder; the oracle of T002 must report "journal gone"; the slot passes only when it does and prints `planted-decline-deletes: rejected` (FR-005)
- [ ] T006 [US1] Register `add_test(NAME backlog.r8_005.ac01 COMMAND mg_studio_tests test_recovery_decline_keeps)` in tests/workspace_saving.cmake beside the MG-1632 block (lines 264-272), copying its ENVIRONMENT (offscreen) and TIMEOUT 300; mark RUN_SERIAL if the classic journal path is shared
- [ ] T007 [US1] If any slot of T002-T004 fails on the current product, fix the decline path in src/gui/mainwindow.cpp (`recoveryOffer_` ~763, `checkRecovery` ~1479 or the workspace decider ~146-167) without new wording

## Phase 3: Polish

- [ ] T008 Run the feature and regression regexes through the test pool (quickstart.md); report the planted line

## Dependencies

T001 -> T002..T005 -> T006 -> T007 (only if needed) -> T008.

## Parallel

T002, T003, T004, T005 are slots in one file: write in sequence.

## Strategy

Single story; whole feature on the studio window slot (about 1 h).
