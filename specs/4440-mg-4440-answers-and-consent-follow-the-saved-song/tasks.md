# Tasks: Answers and consent follow a song from "New song with AI"

**Input**: Design documents from `specs/4440-mg-4440-answers-and-consent-follow-the-saved-song/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/stored-answers.md

**Tests**: asked for by the spec (a check on the person's way and a planted fault for each requirement). GUI checks run offscreen and press the real buttons, with the fake Claude Code program and the mock provider only.

## Phase 1: Setup

- [ ] T001 Read `src/gui/ai_new_song_window.cpp:106-200`, `src/gui/ai_verb_panel.cpp:620-650` and `src/gui/brief_editor.cpp:690-710` again after the merge of MG-4441, MG-4443 and MG-4447; when one of them names the song's ID in a new place, that place takes the ID from the function of T006, too
- [ ] T002 Register the checks `backlog.mg_4440.*` of the spec's table in the CMake files that hold the other checks of the new-song window and of the Claude Code route, with label and offscreen environment as their neighbors

## Phase 2: Foundation (blocks all stories)

- [ ] T003 `WorkspaceService::create` with a given ID in `include/midigenesis/workspace/service.h` and `src/workspace/service.cpp`; without one everything stays as today; a store that already holds a song is still refused; a check beside the other checks of the service (FR-001)
- [ ] T004 `StudioDocument::writeSongFolder` passes a given ID on in `src/gui/document.h` and `src/gui/document.cpp`; the song batch and other callers give none (FR-001)

## Phase 3: User Story 1 - One consent for one song (P1)

**Goal**: The question comes once per song.

**Independent test**: `backlog.mg_4440.ac01_consent_once_cli`, `ac01_consent_once_api`, `ac01_consent_conditions`, `ac01_second_song_asks`, `ac01_failed_save`.

- [ ] T005 [US1] Write these five checks first, in a new check file in `tests/gui/`; see the first two and `ac01_failed_save` fail on today's code (FR-002, FR-003, FR-004, FR-005)
- [ ] T006 [US1] One function for the ID under which a request is filed, in `src/gui/ai_verb_panel.h`, `src/gui/ai_verb_panel.cpp` and `src/gui/brief_editor.cpp`: the one set by the host, else the song's (FR-001, FR-002)
- [ ] T007 [US1] The window in `src/gui/ai_new_song_window.h` and `src/gui/ai_new_song_window.cpp` holds the ID, gives it to `storeChartSong` and `storeSong`, and takes a new one only after a successful save and after the outcome of Apply was written; the sentence of the contract when it stays open (FR-004, FR-005)

## Phase 4: User Story 2 - The song knows its answers (P1)

**Goal**: Every stored answer of the song can be read from the song.

**Independent test**: `backlog.mg_4440.ac01_answers_listed`, `ac01_damaged_row`, `ac01_list_reads_only`, `ac01_empty_list`, `ac01_keyboard`.

- [ ] T008 [P] [US2] Write `ac01_damaged_row` in a new check file in `tests/qt/`: a broken line, a missing file, a file without a record, two records with one number, a `call-1-2.txt`, a path that leads out of the folder (FR-008)
- [ ] T009 [US2] The reader in `include/midigenesis/qt/stored_answers.h` and `src/qt/stored_answers.cpp`, with the fields and order of data-model.md ("newest first; the same time: file name, descending") (FR-007, FR-008)
- [ ] T010 [US2] Write `ac01_answers_listed`, `ac01_list_reads_only`, `ac01_empty_list` and `ac01_keyboard` in the file of T005 (FR-007, FR-009, FR-010, FR-011, FR-012)
- [ ] T011 [US2] The button and the window with list, text, folder button and note in `src/gui/ai_verb_panel.h` and `src/gui/ai_verb_panel.cpp`; object names and texts of `contracts/stored-answers.md`; the data folder comes from the studio's wiring in `src/gui/ai_connection_wiring.cpp`, so that the list works without a connected AI; hidden in the new-song window (FR-007, FR-009, FR-010, FR-011)

## Phase 5: User Story 3 - What isn't saved stays as it is today (P2)

**Goal**: The promise about the place of the answers stays true.

**Independent test**: `backlog.mg_4440.ac01_closed_window`, `ac01_files_stay`.

- [ ] T012 [US3] Write both checks in the file of T005: names and bytes below the data folder before and after Apply and after closing without a song (FR-003, FR-006)

- [ ] T018 [US3] `private.window.sent_from_ai_verbs` and `private.window.sends_not_known` in `tests/gui/test_private_marks_panel.cpp`, `tests/private_marks.cmake`, and the changed sentence in `tests/cli/studio/private_marks_cli_check.cpp` (FR-014, SC-005);
  ticked from a log that names the run's commit and shows all three green
- [ ] T019 [US3] `earlierSends` in `include/midigenesis/workspace/private_present.h` and `src/workspace/private_present.cpp` reads the records that the caller names and answers "none" only when it is known; `src/gui/document.h`, `src/gui/document.cpp`,
  `src/gui/ai_connection_wiring.cpp` name the studio's two records by the song's ID; `src/cli/studio/studio_private.cpp` never claims to know all (FR-014); ticked from the log of T018
- [ ] T020 [US3] The six plants `4440-*` in `C:/GIT/MidiGenesis-tmp/mg-4816/plants-4440`, each red once in the test that it names, and green again without it (FR-014); ticked from the log of the plant round

## Phase 6: Documents and proof

- [ ] T013 [P] `docs/guides/privacy-security.md` ("Where copies are kept", "Claude Code (subscription)") and `docs/guides/ai-composer.md` ("The answer in the AI panel"): the list, and where the answers of an unsaved new song are; no sentence of the consent changes; the check `ac01_pages` (FR-013)
- [ ] T014 Take the new window over into the lists that name windows and buttons (Simple and Professional lists, IA catalogue, coverage and panel reference), when their checks ask for it
- [ ] T015 Plant each fault of the spec's table once, see exactly its check red, and take it back
- [ ] T016 Targeted run: the line in `quickstart.md`, the checks of the changed test folders, and `agent-ninja-product`, because `tests/` changes (FR-012)
- [ ] T017 `/speckit-converge`; checklists read by an independent reader before the merge

## Dependencies

- T003 before T004, both before T007. T006 before T007 and T011.
- User Story 2 needs User Story 1 for the answers from before the save; the reader (T008, T009) needs nothing.
- User Story 3 is a proof on top of User Story 1.

## Parallel example

T008 and T009 (`src/qt`, `tests/qt`) beside T003-T007 (`src/workspace`, `src/gui`); T013 beside all.

## Implementation strategy

First User Story 1 (T001-T007): it ends the second question and puts all files under the right ID. Then the list, which closes AC-1.
