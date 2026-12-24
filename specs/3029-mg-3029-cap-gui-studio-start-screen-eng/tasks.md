---
description: "Task list for MG-3029 Start screen new brief or revise; helpers read the selected draft"
---

# Tasks: MG-3029 Start screen new brief or revise; helpers read the selected draft

**Input**: specs/3029-mg-3029-cap-gui-studio-start-screen-eng/ (spec.md, plan.md, research.md, data-model.md, contracts/start-and-helpers-ui.md)
**Tests**: required; written first. Offscreen; no provider call (AI verbs prepared only, with a mock transport that fails the test if send is called; a mock never counts as a real model).

**Feature CTest regex**: `^(backlog\.cap_3029\..*|core\.shell_start_screen|test_start_screen|test_keyboard_action_map|gui\.menu_letters_free)$`

Tests:
- `core.shell_start_screen` (extended: last-draft codec)
- `backlog.cap_3029.ac01_start_offers_revise` (mg_studio_tests `test_start_screen reviseSelectedSong`)
- `backlog.cap_3029.ac01_helpers_read_selected_draft` (mg_studio_tests `test_helpers_selected_draft`)

**Planted faults**:
- PF-1: a start screen built without the Revise button (test hook): `reviseSelectedSong` must fail.
- PF-2: the AI verbs host factory with "main" hard-coded while draft-1 is selected: `test_helpers_selected_draft` must fail.
- PF-3: Revise that records the draft inside the song folder (the song folder's file hashes change): must fail.
- PF-4: revise with no AI chosen that runs the offline composer: must fail (song bytes change).

## Phase 1: Setup

- [ ] T001 Read src/gui/start_screen.h/.cpp, include/midigenesis/shell/start_screen.h, src/shell/start_screen.cpp, src/gui/composer_tabs.h/.cpp, src/gui/studio_shell.cpp:1135-1340 and 2060-2075, src/gui/document.h:160-180 and 350-358, src/gui/simple_compose_page.h, src/gui/ai_verb_panel.h, src/gui/region_instruction_panel.h, src/gui/candidate_flow_panel.h, tests/gui/test_start_screen.cpp, tests/online_offer.cmake; no change

## Phase 2: Foundational

- [ ] T002 Add to include/midigenesis/shell/start_screen.h and src/shell/start_screen.cpp: `kStartLastDraftKey = "ui/startScreen/lastDraft"`, `std::string encodeLastDrafts(const std::vector<std::pair<std::string,std::string>>&)` and `decode...` per data-model.md ("lines `<location>\t<draft name>`; at most 8; newest first; a location appears once"; bad lines and locations over kMaxRecentLocationChars dropped), `recordLastDraft(list, location, draft)`; extend tests/core_standalone/shell_start_screen_check.cpp with round trip, cap 8, duplicate location, bad lines

## Phase 3: User Story 2 - Helpers read the selected draft (P1) - split 3029a

**Independent test**: `backlog.cap_3029.ac01_helpers_read_selected_draft`

- [ ] T003 [US2] Write tests/gui/test_helpers_selected_draft.cpp: a song folder with branches main and draft-1 whose charts differ; select draft-1; ensure each host (region instructions, AI verbs, kept candidates) shows "Draft: draft-1"; AI verbs prepare (Global change, mock transport) builds from draft-1; switch to main: hosts recreate and read main; a prepared request before the switch is dropped with "The draft changed; prepare again"; PF-2. Register `add_test(NAME backlog.cap_3029.ac01_helpers_read_selected_draft COMMAND mg_studio_tests test_helpers_selected_draft)` in tests/qt/CMakeLists.txt with the offscreen ENVIRONMENT and TIMEOUT 300
- [ ] T004 [US2] In src/gui/composer_tabs.h/.cpp: ComposerServicesProvider gets `setBranchSource(std::function<QString()>)` and `QString branch() const` ("main" when empty); WorkspacePanelHost recreates when (generation, branch) changes; recreating waits while the old panel reports a running send (AI verbs `busy()`), showing "Sending on draft <old>; switches to <new> when done", then proceeds
- [ ] T005 [US2] In src/gui/studio_shell.cpp: set the branch source to `w_->document()->activeBranch()`; the factories at 1227, 1248 and 1324 pass `provider->branch()`; on document `changed()` ask visible hosts to ensurePanel; record the draft with recordLastDraft on each successful switchBranch and on project open (studio settings only)
- [ ] T006 [P] [US2] Add the "Draft: <name>" header label (object names `regionInstructionDraftLabel`, `aiVerbDraftLabel`, `candidateFlowDraftLabel`) to src/gui/region_instruction_panel.cpp, src/gui/ai_verb_panel.cpp, src/gui/candidate_flow_panel.cpp; AI verbs exposes `bool busy() const` and shows "The draft changed; prepare again" when built with a dropped-request note

## Phase 4: User Story 1 - New brief or revise at the start (P1) - split 3029b

**Independent test**: `backlog.cap_3029.ac01_start_offers_revise`

- [ ] T007 [US1] Add slot `reviseSelectedSong` to tests/gui/test_start_screen.cpp: no selection -> startRevise disabled with the reason; recent song with recorded draft-1 -> Revise opens it on draft-1, Compose label "Revising <song> (draft draft-1)", focus in the description; missing draft -> main with the stated reason; New song from a brief leaves the song folder's file hashes unchanged; with a mock AI chosen, Revise song prepares the AI verbs' Global change (no send); with no AI chosen, the reason is shown, Open in Edit offered, song bytes unchanged (PF-4); PF-1, PF-3. Register `add_test(NAME backlog.cap_3029.ac01_start_offers_revise COMMAND mg_studio_tests test_start_screen reviseSelectedSong)` in tests/qt/CMakeLists.txt with the offscreen ENVIRONMENT and TIMEOUT 300
- [ ] T008 [US1] In src/gui/start_screen.h/.cpp: heading label `startNewHeading` "New song from a brief" above the two existing choices; button `startRevise` "&Revise this song" with accessible name/description; enable rule from refresh(); `reviseSelectedRecent()` opens as openSelectedRecent, reads kStartLastDraftKey from the shell's user settings, switches the draft, and calls `shell_->enterRevising(song, draft)`; Tab order Compose with AI, Compose offline, Revise, recent list, Open, Close
- [ ] T009 [US1] In src/gui/studio_shell.cpp: `enterRevising(song, draft)` switches to Compose and sets the Compose page's revise mode; the revise handler calls the AI verbs host panel's setVerb(GlobalChange), setSentence and prepare and shows it, or returns the existing unavailable reason
- [ ] T010 [US1] In src/gui/simple_compose_page.h/.cpp: `setReviseMode(song, draft)` / `clearReviseMode()`, label `composeReviseTarget`, Create text "Revise song", button `composeNewInstead` "New song instead" (unsaved-changes question, then an empty song), `setReviseHandler(std::function<QString(const QString&)>)`; with a non-empty reason the alternative button reads "Open in Edit"

## Phase 5: Polish

- [ ] T011 Add a "Start screen" line under the Studio 2.0 section of tools/repo_check/data/ux/keyboard.md: "Revise this song: Alt+R (start screen; enabled with a recent song selected)"; run test_keyboard_action_map and gui.menu_letters_free
- [ ] T012 Add rows for new tests dropped by the gate core filter to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted), if the filter drops them
- [ ] T013 Run the feature CTest regex through the test token; record the results in quickstart.md

## Dependencies

- T002 before T005 and T008; T004 before T005; T006 with T005; T009 needs T005 (AI verbs host) and T010.
- 3029a (T003-T006) can merge before 3029b (T007-T010).

## Parallel examples

- T003 and T007 (two test files); T006 (three panel files) beside T004.

## Implementation strategy

MVP = 3029a (helpers read the selected draft), then 3029b. About 4 h in total; split as proposed.

## Phase 6: Convergence

- [ ] T014 Make the AI verbs, region instructions and kept candidates panels read and write the selected draft, name it and re-read on a switch (drop a prepared unsent request with "The draft changed; prepare again") per FR-006, SC-003 (missing)
- [ ] T015 Add the start screen's "New song from a brief" heading and "Revise this song" (Alt+R), the last-selected-draft record in studio settings and the revise mode of the Compose page per FR-001, FR-002, FR-005, FR-007, FR-010, SC-001, SC-002 (missing)
- [ ] T016 Hand the revise description to the AI verbs' Global change, and show the reason with Open in Edit when no AI is chosen, per FR-003, FR-004 (missing)
- [ ] T017 Register and pass backlog.cap_3029.* in the gate's product scope with both planted runs rejected, provider-free, per FR-008, FR-009, SC-004 (missing)
