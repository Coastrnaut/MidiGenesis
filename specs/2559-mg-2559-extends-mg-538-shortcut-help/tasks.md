# Tasks: MG-2559 Editing context after a setup retry

**Input**: spec.md, plan.md, research.md, contracts/retry-focus.md
**Tests**: required (ledger test backlog.r8_286.ac01)

**CTest regex**: `^(backlog\.r8_286\.ac01|test_ai_connection_wiring|test_connection_timeout_status)$`

**Planted faults** (temporary, one at a time; each must fail backlog.r8_286.ac01, then be reverted):
- PF-1: no focus return and no line (MG-538 as passed: the new code paths disabled).
- PF-2: focus left on the hidden Retry (skip the `setFocus` call in `apply`).
- PF-3: the line shown even after the person moved focus away (skip the `focusWidget() == returnTo_` test).

**Corrected 2027-01-01** (research note QTI): the return is done by src/gui/ai_connection_wiring.cpp (it knows the editors), which the
indicator asks with `retryLeavesFocus` just before Retry hides; T002 to T006 are met in that form. The test reaches Retry with Tab key
presses from the roll, never with setFocus, and with a pointer click. T010 to T014 name the same work as T002 to T009. PF-1 to PF-3 are
not run (decision 494, no risk area).

## Phase 1: Setup

- [x] T001 Read src/gui/connection_status_indicator.h/.cpp (Retry 24-30, apply 40-57, retry 72-76), src/gui/ai_connection_wiring.h/.cpp (constructor 21-46, runCheck 120-136), src/gui/studio_shell.h:188 (layeredRoll), src/gui/pianoroll_raster.h:122 (modeText) and tests/gui/test_ai_connection_wiring.cpp (opts 27-38, retryRunsOneCheckOfTheSameProvider 115-147)

## Phase 2: Foundational

- [x] T002 In src/gui/connection_status_indicator.h/.cpp add `QPointer<QWidget> returnTo_`, `bool retryHadFocus_ = false`, signal `returnedToEditing(QWidget* editor)` and public slot `checkSkipped()`; in the constructor connect `qApp` `QApplication::focusChanged(old, now)` to store `returnTo_ = old` when `now == retry_` and `old` is not inside this indicator nor inside the parent window's status bar

## Phase 3: User Story 1 - back to editing after Retry (P1)

- [x] T003 [US1] In `ConnectionStatusIndicator::retry()` set `retryHadFocus_ = retry_->hasFocus()` before `apply(t)` and clear it again when `!t.changed` (no retry was available: `ConnectionStatusMachine::retryRequested`, src/ai/provider/connection_status.cpp:248-256, returns unchanged; a started retry sets Connecting and `retryAvailable = false`); in `apply`, right after `retry_->setVisible(...)`, when `retryHadFocus_ && !retry_->isVisible() && returnTo_ && returnTo_->isVisible() && returnTo_->isEnabled()` call `returnTo_->setFocus(Qt::OtherFocusReason)`
- [x] T004 [US1] In `apply`, when the new state is no longer Connecting (from `onConnected` or `onFailure`) and a retry is pending, and in `checkSkipped()` (which may run inside `apply`, because `retryRequested` is emitted at its end and `runCheck` calls back synchronously; emit after the visibility and focus updates so the order is safe): emit `returnedToEditing(returnTo_)` only if `QApplication::focusWidget() == returnTo_` (or a child of it); then clear `returnTo_` and `retryHadFocus_`
- [x] T005 [US1] In src/gui/ai_connection_wiring.cpp connect `returnedToEditing` to a lambda: context = `roll->modeText()` when the editor is or is inside `window_->studioShell()->layeredRoll()`, else the editor's `accessibleName()`; text = `tr("Back to editing: %1").arg(context)`; `statusBar()->showMessage(text, 10000)` only when `statusBar()->currentMessage()` is empty; always `alertCenter()->post(AlertKind::Provider, AlertLevel::Polite, text)`
- [x] T006 [US1] In `AiConnectionWiring::runCheck` (src/gui/ai_connection_wiring.cpp:125), when no checker exists call `indicator_->checkSkipped()` before returning
- [x] T007 [US1] Add slot `returnsToTheRollAfterRetry` to tests/gui/test_ai_connection_wiring.cpp: studio2 MainWindow (opts as in the file), a scripted local checker (MOCK, contacts nothing) driven by a flag for ok or failed; bring the status to "error" as in retryRunsOneCheckOfTheSameProvider; give the roll focus, record its note cursor, selection, `toJson(song)` and revision; move focus to Retry (`setFocus` on the button, so `focusChanged` records the roll) and press Space; check at once `QApplication::focusWidget()` is the roll (PF-2); `QTRY_VERIFY` the status line starts with "Back to editing: " and contains `roll->modeText()`; song, revision, cursor and selection unchanged; repeat with the checker failing (Retry visible again, focus still the roll, failure alert posted); repeat moving focus to the track panel during a slow check (a checker that waits on a flag) and expect no "Back to editing" line (PF-3); repeat with a Claude provider and no checker (line at once); repeat coming from the track panel instead of the roll (focus back there, line names its accessible name; scenario 4); repeat hiding the roll during a slow check (no line, focus not on Retry; Edge Cases)
- [x] T008 [US1] Register in tests/qt/CMakeLists.txt beside backlog.cap_0570 (line 849): `add_test(NAME backlog.r8_286.ac01 COMMAND mg_studio_tests test_ai_connection_wiring returnsToTheRollAfterRetry)` with TIMEOUT 300, RESOURCE_LOCK qt-offscreen and the offscreen ENVIRONMENT (comment `# MG-2559`)

## Phase 4: Polish

- [x] T009 (decision 494: planted faults not demanded) Run the CTest regex through the test token; apply PF-1, PF-2, PF-3 one at a time, record the failures, revert

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009.

## Parallel

T007 (test) can be drafted beside T003-T006; the source tasks share two files and run in order.

## Strategy

One story; commit after T004, T006, T008, T009.

## Phase 5: Convergence

- [x] T010 Record the editor the person came to Retry from and return focus to it when Retry hides, in src/gui/connection_status_indicator.h/.cpp (`returnTo_`, `retryHadFocus_`, focusChanged hook) per FR-001 (missing)
- [x] T011 Never leave focus on the hidden Retry; fall back to the window's focus rule when the editor is gone or hidden per FR-003 (missing)
- [x] T012 Emit `returnedToEditing` when the check ends (and `checkSkipped()` from AiConnectionWiring::runCheck when no checker runs), and show and politely announce "Back to editing: <context>" for 10 s without replacing a newer message, in src/gui/ai_connection_wiring.cpp per FR-002 (missing)
- [x] T013 Add slot `returnsToTheRollAfterRetry` to tests/gui/test_ai_connection_wiring.cpp covering SC-001 (connected and failed again), SC-002 (one line, none after moving away), SC-003 and FR-004 (song, revision, active track, cursor, selection unchanged) and FR-005 (scripted mock, same provider, one check), and register it as backlog.r8_286.ac01 in tests/qt/CMakeLists.txt per FR-006 (missing)
- [x] T014 (decision 494: planted faults not demanded) Run the planted faults PF-1..PF-3 against backlog.r8_286.ac01 and record each failure per SC-004 (missing)
