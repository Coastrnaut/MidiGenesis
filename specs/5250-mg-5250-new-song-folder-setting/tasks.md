# Tasks: A setting says where new songs are saved

**Input**: Design documents from `specs/5250-mg-5250-new-song-folder-setting/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md
**Tests**: written first and seen red.

A box is ticked only from a log or an outside reader's written report.

## Phase 1: Setup

- [x] T001 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, "met T001 to T015 and T017"; green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) Add tests/gui/test_new_song_folder.cpp to `mg_studio_tests` with its slots and the five CTest names of the plan in tests/qt/CMakeLists.txt

## Phase 2: Foundational (blocks all stories)

- [x] T002 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, "met T001 to T015 and T017"; green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) `newSongFolder`, `defaultNewSongFolder`, `setNewSongFolder` and `whyFolderUnusable` in src/gui/new_song_folder.h and src/gui/new_song_folder.cpp, registered in src/gui/CMakeLists.txt. A stored value is "a full path; no value or an empty one: the default; not a full path: the default, and the setting's page says so" (FR-001, FR-002, FR-005, FR-012)

## Phase 3: User Story 1 - One setting for both ways (P1)

**Goal**: page New song, New song with AI and a batch song use the setting. **Independent test**: `ac01_all_three_ways`, `ac02_default_stays`.

- [x] T003 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, "met T001 to T015 and T017"; green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US1] Write `allThreeWaysUseTheSetting`, `defaultStays` and `keptDraftFollows` in tests/gui/test_new_song_folder.cpp and see them red. The first one sets the folder on the setting's page by keyboard, finds the entry by the settings search, opens the studio again (US1 scenario 6), and checks that no request holds the path (FR-004) and that the old folder's files keep their bytes (SC-004)
- [x] T004 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, "met T001 to T015 and T017"; green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US1] `StudioShell::newSongFolder()` reads the setting and `setNewSongFolder()` writes it in src/gui/studio_shell.h and src/gui/studio_shell.cpp (FR-001)
- [x] T005 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, "met T001 to T015 and T017"; green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US1] The window asks for the folder when it saves, in src/gui/ai_new_song_window.h and src/gui/ai_new_song_window.cpp (FR-001, FR-010)
- [x] T006 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, "met T001 to T015 and T017"; green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US1] The page fills in the setting's folder and notes `quickstart/filledFolder` with the draft in src/gui/quick_start_wizard.h and src/gui/quick_start_wizard.cpp (FR-011)
- [x] T007 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, "met T001 to T015 and T017"; green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US1] The entry `advanced.newSongs` in src/shell/settings_catalog.cpp, `NewSongFolderPage` in src/gui/new_song_folder.cpp and its factory in src/gui/settings_window.cpp (FR-003, FR-006)

## Phase 4: User Story 2 - A synced folder is named before (P1)

**Goal**: warning in three places, suggestion in two. **Independent test**: `synced_is_named`.

- [x] T008 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, "met T001 to T015 and T017"; green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US2] Write `syncedFolderIsNamed` in tests/gui/test_new_song_folder.cpp and see it red
- [x] T009 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, "met T001 to T015 and T017"; green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US2] `folderWarning` and `suggestedSongFolder` in src/gui/new_song_folder.cpp, by the rules of `composer::checkLocation` and `locationRisk` (FR-007, FR-008)
- [x] T010 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, "met T001 to T015 and T017"; green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US2] The warning and the button on the setting's page and on the page New song in src/gui/new_song_folder.cpp and src/gui/quick_start_wizard.cpp (FR-008)
- [x] T011 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, "met T001 to T015 and T017"; green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US2] The line with the folder in src/gui/ai_new_song_window.cpp, shown again after a change in the settings from src/gui/settings_window.cpp, and when the window becomes active again (FR-009)

## Phase 5: User Story 3 - A folder that can't be used costs nothing (P2)

**Goal**: told before the send; a paid song is saved after a change. **Independent test**: `unusable_folder`.

- [x] T012 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, "met T001 to T015 and T017"; green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US3] Write `unusableFolderCostsNothing`, `otherReasonOffersNoSave` and `changeByAnotherProgramIsSeen` in tests/gui/test_new_song_folder.cpp and see them red
- [x] T013 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, "met T001 to T015 and T017"; green in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) [US3] The reason in the window's line and on the setting's page in src/gui/ai_new_song_window.cpp and src/gui/new_song_folder.cpp (FR-005, FR-010). The button Save the song comes only when the folder is the reason

## Phase 6: A profile of its own (lead, 2026-12-28)

- [ ] T019 With a profile of its own nothing of the person's is suggested: `ownProfileNamesNothingOfThePerson` in tests/gui/test_new_song_folder.cpp, red before the repair; `qt::studioHomeFolder()` in include/midigenesis/qt/studio_profile.h and src/qt/studio_profile.cpp, used by src/gui/new_song_folder.h; `build.studio_own_profile` green (FR-013). Open until the log of the lead's run exists

## Phase 7: Polish

- [x] T014 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, "met T001 to T015 and T017"; confirmed in `closeout/box-verdicts-g14.md`, fourth batch) [P] Where the setting is, in docs/guides/quickstart.md and docs/guides/professional.md
- [x] T015 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; backlog.mg5250.*, test_new_song_folder, test_quick_start_wizard and test_settings_window Passed in gate 14, MG-1807 run 20261228T230637Z, per `closeout/box-verdicts-g14.md`, fourth batch) Run the tests of the page New song, the settings window, New song with AI, the batch window and the older tests with the setter
- [ ] T016 The three planted faults of plan.md as patches, run only on the lead's order (AC-3)
- [x] T017 (outside reader: `closeout/converge-4461-g12.md` second reading of MG-5250, met; plan line changed only by the FR-013 sentence, no product text, per `closeout/box-verdicts-g14.md`, fourth batch) The texts of plan.md equal the product's in specs/5250-mg-5250-new-song-folder-setting/plan.md
- [x] T018 (`closeout/box-verdicts-g14.md`, fourth batch, outside reader: MET, e490204394 and eca72fd437 come before lists commit e0f9d1cc16; ux.inventory_drift Passed in gate 14, MG-1807 run 20261228T230637Z) Generated lists in a last commit of their own

## Dependencies

T001, T002 → US1 → US2 and US3 (same files). T014 any time. T019 after US2. T015 to T017 after all stories and T019. T018 last.

## Parallel example

T014 beside any story.

## Implementation strategy

US1 alone closes the gap; US2 and US3 follow in the same branch.
