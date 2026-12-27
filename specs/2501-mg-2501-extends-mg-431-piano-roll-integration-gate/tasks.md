# Tasks: MG-2501 Piano roll edit announcements

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/roll-announcements.md
**Tests**: required (AC-1, backlog.r8_228.ac01)

**CTest regex**: `^(backlog\.r8_228\.ac01|test_layered_roll_gate|test_accessible_alerts)$`

**Planted faults** (each must make the named test fail, then be reverted):
- PF-1: `connectRollAnnouncements` body empty (the MG-431 behaviour as passed) -> backlog.r8_228.ac01 fails (no RollEdit alert after a nudge).
- PF-2: RollEdit keeps the repeat guard (remove it from the `last.clear()` condition) -> the nudge-nudge case in backlog.r8_228.ac01 and the RollEdit case in test_accessible_alerts fail.
- PF-3: refusals posted Polite -> the locked-track case fails (level Assertive expected).
- PF-4: `editCommitted` emitted before `doc_->apply` returns, also on failure -> the refused-edit case sees a polite alert and fails.

## Phase 1: Setup

- [ ] T001 Read src/gui/accessible_alerts.h/.cpp, src/gui/pianoroll_edit.h/.cpp (submit 386-398, expression 375-384, scoped undo 41-50), src/gui/pianoroll_raster.cpp (editRefused 347, 358, 879, 1031, 1170), src/gui/studio_shell.cpp:572-601, src/gui/aux_window.cpp:48 and tests/gui/test_layered_roll_gate.cpp

## Phase 2: Foundational

- [ ] T002 Add `AlertKind::RollEdit` after AiChange in src/gui/accessible_alerts.h, grow `last_[5]` to `last_[6]`, and clear the repeat guard for RollEdit as for AiChange in src/gui/accessible_alerts.cpp `AlertCenter::post` (data-model: "Repeat guard: off for RollEdit")
- [ ] T003 [P] Add a RollEdit case to tests/gui/test_accessible_alerts.cpp: the same text posted twice gives two history entries

## Phase 3: User Story 1 - committed and refused roll edits are spoken (P1)

**Goal**: every committed roll edit raises one polite announcement with its undo label; every refusal one assertive announcement.
**Independent test**: backlog.r8_228.ac01 in the MG-431 gate song.

- [ ] T004 [US1] Add signal `editCommitted(const QString& undoLabel)` to `LayeredRollEditor` in src/gui/pianoroll_edit.h; emit it in src/gui/pianoroll_edit.cpp after `doc_->apply` returns true in `submit` (the describeEdit text), in `submitExpression` (the edit label) and in the scoped undo handler (the status text it shows, also "No active track to undo in." and the refusal text)
- [ ] T005 [US1] Declare and define `connectRollAnnouncements(LayeredRollEditor*, LayeredRollWidget*, AlertCenter*)` in src/gui/pianoroll_edit.h/.cpp: editCommitted -> post(RollEdit, Polite, text); LayeredRollWidget::editRefused -> post(RollEdit, Assertive, message); null AlertCenter does nothing
- [ ] T006 [US1] Call it in src/gui/studio_shell.cpp after the editor is created (line 572) with `w_->alertCenter()`, and in src/gui/aux_window.cpp after line 48 with `main->alertCenter()`
- [ ] T007 [US1] Add slot `announcesEdits` to tests/gui/test_layered_roll_gate.cpp: an AlertCenter on the roll with a recording status function, `connectRollAnnouncements`, an accessibility update handler (QAccessible::installUpdateHandler) counting announcement events; keyboard nudge, resize, velocity, paste and delete each give exactly one Polite RollEdit entry equal to the undo label (SC-001); nudge twice gives two; nudge on the locked track gives one Assertive entry with the shown refusal text (SC-002); a zero-distance drag gives none; focus stays on the roll; song bytes and the workspace revision equal those of the same edits with no AlertCenter connected (SC-003); with QAccessible inactive no announcement event is counted but status text is recorded; one pointer drag of a note gives one Polite entry (Scenario 5); the nudge case repeated on a StudioDocument with no workspace attached (classic .mgproj kind) gives the same entry and the same song bytes (FR-005)
- [ ] T008 [US1] Register `add_test(NAME backlog.r8_228.ac01 COMMAND mg_studio_tests test_layered_roll_gate announcesEdits)` in tests/qt/CMakeLists.txt beside backlog.cap_0572 (line 560) with TIMEOUT 300 and the offscreen ENVIRONMENT

## Phase 4: Polish

- [ ] T009 Run PF-1..PF-4 one at a time, record each failure, revert
- [ ] T010 Run the CTest regex through the test token; no provider calls (none are reachable from these tests)

## Dependencies

T001 -> T002 -> T004 -> T005 -> T006; T003 after T002; T007 after T005; T008 with T007; T009, T010 last.

## Parallel

T003 beside T004-T006 (different files).

## Strategy

MVP = Phase 3; one group commit after T008, then the planted-fault run.

## Phase 5: Convergence

- [ ] T011 Announce every committed layered-roll edit (keyboard, pointer, expression) politely with its undo label: add an `editCommitted` signal to LayeredRollEditor emitted after `doc_->apply` succeeds, and post it to the AlertCenter in StudioShell and AuxWindow per FR-001 (missing)
- [ ] T012 Add the repeat-free RollEdit (or reuse Edit) kind for committed edits so nudge, nudge gives two announcements per FR-003 (missing)
- [ ] T013 Announce the roll's scoped undo (Ctrl+Alt+Z) result, "No active track to undo in." and its refusal through the AlertCenter per FR-004 (missing)
- [ ] T014 Connect the extra roll window's (AuxWindow) `editRefused` to the AlertCenter so its refusals are announced assertively, like the main roll's MG-2522 hook in mainwindow.cpp per FR-002 (partial)
- [ ] T015 Add slot `announcesEdits` to tests/gui/test_layered_roll_gate.cpp covering SC-001 (5 edit kinds, one alert each), SC-002 (one assertive refusal, none without a client), SC-003 and FR-005 (song bytes and revision unchanged, workspace and classic kinds), and register it as backlog.r8_228.ac01 in tests/qt/CMakeLists.txt per FR-006 (missing)
- [ ] T016 Run the planted faults PF-1..PF-4 against backlog.r8_228.ac01 and record each failure per FR-006 (missing)
