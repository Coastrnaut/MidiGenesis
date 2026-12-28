# Tasks: A proposal is made on the song with the edit that is still waiting

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md)

**Boxes**: left open by the author; the lead has them ticked from outside. What was done and where the proof is stands at the end of each line once it is there.

## Phase 1: Setup

- [ ] T001 Give `test_mg5266_waiting_edit_proposals` a time limit and the lock of the offscreen window tests in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 In tests/gui/test_mg5266_waiting_edit_proposals.cpp: a window with a song folder in a temporary folder, storing on the window's own thread, a pause of 2000 ms, and an edit that is checked to be waiting (FR-002, research R1 and R2)

## Phase 3: User Story 1 - An extension's proposal holds the edit made just before (P1)

**Goal**: the command works on the song with the edit. **Independent test**: the case for the extension alone.

- [ ] T003 [US1] The case for the extension in tests/gui/test_mg5266_waiting_edit_proposals.cpp: used once before the edit (R3), then edit, the menu's action, the proposal's track, accept, the edited note and the extension's notes (FR-001, FR-003, FR-004)

## Phase 4: User Story 2 - A motif's answer follows the edit made just before (P1)

**Goal**: the answer is the changed motif. **Independent test**: the case for the motif alone.

- [ ] T004 [US2] The case for the motif in tests/gui/test_mg5266_waiting_edit_proposals.cpp: edit a note of the motif, click the button, the proposal's version and song, accept, the notes written out by hand (FR-001, FR-003, FR-004)

## Phase 5: Polish

- [ ] T005 Red: the test file on `20479b7e12` with the address checker, each case alone; the output is kept in red-20479b7e12.txt in this folder (FR-005, SC-001). Done: 2 of 2 red, at mainwindow.cpp:3260 and develop_idea_panel.cpp:243; [red-20479b7e12.txt](red-20479b7e12.txt)
- [ ] T006 Green: 20 repeats on this branch without the checker and 20 with it (SC-002); the time without it (SC-003). Done on macOS: 20 of 20 and 20 of 20; 0.6 s; [green-macos.txt](green-macos.txt)
- [ ] T007 No program file differs: `git diff --stat` of this feature's commits names only tests/ and this folder (FR-006)
- [ ] T008 Windows and Linux: the lead's gate (not possible on the Mac)

## Dependencies

T001 and T002 before T003 and T004. T005 and T006 need both cases.

## Parallel work

None: one file.

## Strategy

Both cases together; each can be run alone.
