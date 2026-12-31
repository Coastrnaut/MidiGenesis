# Tasks: The Brief panel follows the branch and the song in front (MG-4942)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/kept-texts.md, quickstart.md

**Tests**: asked for by the spec (the fault confirmed first) and by SC-001 to SC-004.

## Phase 1: Setup

- [ ] T001 Play the fault as found (switch, one word, save, switch back, compare both briefs) in tests/gui/test_mg4942_brief_follows_branch.cpp, and record it red on the code before the repair

## Phase 2: Foundational (blocks all stories)

- [ ] T002 Let `BriefPanel::reload` in src/gui/brief_panel.h and src/gui/brief_panel.cpp show the stored brief or empty fields without storing anything, and answer whether the person typed a text that the song doesn't have
- [ ] T003 Split the file-writing part out of `keepOtherWindowsText` in src/gui/mainwindow.h and src/gui/mainwindow.cpp, with the reason as part of the file name; an existing file is never replaced

## Phase 3: User Story 1 - See the brief of the branch in front (P1)

**Goal**: each branch keeps and shows its own brief. **Independent test**: two branches, one word.

- [ ] T004 [US1] Reload the Brief panel after every switch in `switchBranchInteractive` in src/gui/mainwindow.cpp
- [ ] T005 [US1] Play a branch without a brief, and a word that was not saved yet, in tests/gui/test_mg4942_brief_follows_branch.cpp

## Phase 4: User Story 2 - See the brief of the song that was opened (P1)

**Goal**: the panels show the song's texts at every door. **Independent test**: open a song in a running window.

- [ ] T006 [US2] Show the song's brief and plan text after every opening in `afterSongAttached` in src/gui/mainwindow.cpp; a text typed before becomes the song's or goes into a named file (contracts/kept-texts.md)
- [ ] T007 [US2] Compare again after New song has stored its brief in src/gui/studio_shell.cpp
- [ ] T008 [US2] Play an opening with nothing typed, with two typed texts, into a song without texts, and New song after a typed brief, in tests/gui/test_mg4942_brief_follows_branch.cpp

## Phase 5: User Story 3 - No text goes without a word (P2)

**Goal**: a text that the song did not take is in a named file. **Independent test**: a plan text over the limit.

- [ ] T009 [US3] Before a switch, keep a text that the song did not take in a named file, or refuse the switch, in src/gui/mainwindow.cpp
- [ ] T010 [US3] Copy an unreadable stored brief into a named file at the first edit in src/gui/brief_panel.cpp and src/gui/studio_shell.cpp
- [ ] T011 [US3] Play the plan text that is too long (with a file, and without one) and the unreadable brief in tests/gui/test_mg4942_brief_follows_branch.cpp

- [ ] T014 [US3] Say at the typing that the song did not take the text, and stop when it takes a later one, in src/gui/mgl_editor.h, src/gui/mgl_editor.cpp and src/gui/brief_panel.cpp
- [ ] T015 [US3] Before the window closes, keep each text that stands only in it (not taken, or typed in a read-only song) in a named file and say where; ask when no file can be written; at the end of the Windows session write the files without a question, in src/gui/mainwindow.h, src/gui/mainwindow.cpp, src/gui/document.h and src/gui/document.cpp
- [ ] T016 [US3] Say when an opening leaves a text only in the window, and post a staying notice for a file written at a switch, in src/gui/mainwindow.cpp
- [ ] T017 [US3] Keep the loaded value of every field that the person did not change, and show a style or tuning that the list lacks by its name, in src/gui/brief_panel.h and src/gui/brief_panel.cpp
- [ ] T018 [US3] Play T014 to T017, a read-only song at an opening, a switch and a close, equal texts, and a text put below the plan, in tests/gui/test_mg4942_brief_follows_branch.cpp

- [ ] T019 [US3] Write no file for a text that looks like it holds an access key, say so without the key, and refuse the switch or ask at the close, in src/gui/mainwindow.cpp and src/gui/brief_panel.cpp, with the check of MG-4498
- [ ] T020 [US3] Play T019 while typing (the panel says it at the letter that makes the key), at a switch, a close, an opening, the end of the Windows session, with an unreadable brief and with an ordinary word such as SK-Bratislava, in tests/gui/test_mg4942_brief_follows_branch.cpp; play a stop while an old new-song draft is cleaned, in tests/gui/test_quick_start_wizard.cpp
- [ ] T021 [US3] Ask nothing at a close behind the end of the Windows session about a text that was kept then, and give the same text one file, in src/gui/mainwindow.cpp; send the signal itself in tests/gui/test_mg4942_brief_follows_branch.cpp

## Phase 6: Polish

- [ ] T012 Plant eleven faults and record the red results: no reload on a switch; no reload after opening; a typed text given up without a file; a switch that ignores a text the song did not take; a close that ignores it; a refusal that isn't said while typing; a value rounded by an edit elsewhere; a key written to a file; the rest of a text lost at the end of a session; an old draft removed before it is written back; a question at a close behind the end of the session
- [ ] T013 Run the feature's test, the tests of quickstart.md, the window tests, and `ctest --preset agent-ninja-product`

## Dependencies

T002, T003 → T004, T006, T009, T010, T015, T016. T002 also blocks T017. T007 follows T006. T012 and T013 need a build.

## Parallel Opportunities

T002 and T003 change different files. T005, T008, T011 and T018 are cases of one file.

## Implementation Strategy

First US1 (the fault as reported), then the openings, then the texts that the song did not take.
