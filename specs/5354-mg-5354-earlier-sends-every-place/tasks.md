# Tasks: Earlier sends from every place

**Input**: Design documents from `/specs/5354-mg-5354-earlier-sends-every-place/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/notice.md

**Tests**: asked for (test first). A box is ticked only from a reviewer's report or a test log.

**Format**: `[ID] [P?] [Story?] Description with file path`

## Phase 1: Setup

- [ ] T001 Register `earlier_sends_check` as `backlog.mg_5354.<case>` in tests/private_marks.cmake and the slots of `test_mg5354_earlier_sends` in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 `EarlierSend::cutOff`, `EarlierSends::unread`, `EarlierSends::noFolder` and the new parameter of `earlierSends` in include/midigenesis/workspace/private_present.h

## Phase 3: User Story 1 - See the sends of the AI panel before marking a part private (P1)

**Goal**: every recorded send is listed. **Independent test**: `panelSendsAreListed`.

- [ ] T003 [US1] Cases `places` and `new_song` in tests/core_standalone/earlier_sends_check.cpp
- [ ] T004 [US1] Tests `panelSendsAreListed` and `newSongSendsAreListed` in tests/gui/test_mg5354_earlier_sends.cpp
- [ ] T005 [US1] The calls of one song, own key and keys marked `song-stored` with its number, in include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp
- [ ] T006 [US1] The Claude Code records of the song folder, of the data folder and of the numbers whose `song_stored` line names this song, in src/workspace/private_present.cpp
- [ ] T007 [US1] The line `song_stored` ("the number of the stored song; no title, no path") in include/midigenesis/qt/cli_studio_route.h and src/qt/cli_studio_route.cpp, written by src/gui/ai_new_song_window.cpp, which marks the Claude API record too
- [ ] T008 [US1] The data folder in src/gui/document.h, src/gui/document.cpp, src/gui/mainwindow.cpp and src/cli/studio/studio_private.cpp

## Phase 4: User Story 2 - A gap in the records is said (P1)

**Goal**: no "no earlier send" over a gap. **Independent test**: `gaps`.

- [ ] T009 [US2] Cases `gaps`, `cut_off` and `words` in tests/core_standalone/earlier_sends_check.cpp; the notice of a song without a folder in tests/gui/test_mg5354_earlier_sends.cpp
- [ ] T010 [US2] Unread places, cut-off calls and booked requests without an exchange in src/workspace/private_present.cpp and src/ai/api_verb_route.cpp; the sentences of contracts/notice.md in src/workspace/private_present.cpp

## Phase 5: Polish

- [ ] T011 [P] A data folder of their own for tests/gui/test_private_marks_panel.cpp and tests/cli/studio/private_marks_cli_check.cpp, so that no test looks into the person's folder
- [ ] T012 [P] Which folders the command reads, on the page of `studio private`
- [ ] T014 [US1] Outside reading: cases `two_songs`, `other_answer` and `not_sent` and four rows of `gaps` in tests/core_standalone/earlier_sends_check.cpp; `twoSongsFromOneWindow`, `linkThatCannotBeWritten` and `unusedAnswerStaysWithItsSong` in tests/gui/test_mg5354_earlier_sends.cpp
- [ ] T015 [US1] The list `stored-songs.jsonl` in src/ai/api_verb_route.cpp, written by src/gui/ai_new_song_window.cpp, which says when a link can't be written
- [ ] T016 [US2] Requests gone from a Claude API record, and requests that never left, in src/ai/api_verb_route.cpp
- [ ] T017 [US2] The studios with `--profile` in the notice of src/cli/studio/studio_private.cpp
- [ ] T013 Build, then `ctest -R "mg_5354|private\.|mg_5228|mg_5284|api_verb_route"` and the area tests on the merged tree; the log is named here

## Dependencies

- T001 and T002 first; T003 and T004 before T005 to T008; T009 before T010; T014 before T015 to T017; T013 last. T011 goes with T008.

## Implementation strategy

Story 1 closes the gap that was found. Story 2 makes the sentence true in the cases that remain.
