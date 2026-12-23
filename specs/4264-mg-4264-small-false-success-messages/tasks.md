# Tasks: Small messages that report less than happened (MG-4264)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/messages.md

**Tests**: written first for each message. A box is ticked only from a log of a build or a test run.

## Phase 1: Setup

- [ ] T001 Register `cli.small_messages` in tests/cli/CMakeLists.txt, and its writer of synthetic MIDI files as the case `write_left_out` in tests/core_standalone/song_open_check.cpp; register `backlog.mg_4264.left_out_tracks_are_named` in tests/workspace_import.cmake

## Phase 2: Foundational

No shared step; the five stories are independent of each other.

## Phase 3: User Story 1 - Every track that was left out is named (P1)

**Goal**: number, name and place of each track that the header does not count. **Independent test**: part 1 of the script.

- [ ] T002 [US1] Test: `chart-import` and `studio album add-track --song` with a file whose header counts two tracks too few, one of them without a name; the same file with a right header gives no new field and no warning, in tests/cli/small_messages.cmake
- [ ] T017 [US1] Test: a left-out track that is damaged or cut off keeps its place in the list, 300 left-out tracks give 256 names and the number of the others, and a name with unreadable letters is shown as readable text, in tests/core_standalone/song_open_check.cpp
- [ ] T003 [US1] The reader keeps "at most 256 entries" of left-out tracks with number and readable name (empty when it cannot be read), and one function makes the sentence, in include/midigenesis/midi/smf.h and src/midi/smf.cpp
- [ ] T004 [US1] The sentence in the import note in src/midi/song_open.cpp; the workspace import passes the note on
- [ ] T005 [US1] The loss in src/mgl/chart_import.cpp, the warning in src/cli/main.cpp, the warning in src/cli/studio/studio_album_export.cpp

## Phase 4: User Story 2 - A part that a section should have and does not is named (P1)

**Goal**: one note for each silent listed part. **Independent test**: part 2 of the script.

- [ ] T006 [US2] Test: a section with strings that nobody has, a section that does not carry the source, a role listed twice; the plan without these gives no such note, in tests/cli/small_messages.cmake
- [ ] T007 [US2] The notes from the table of sounding parts in src/arrange/song_from_source.cpp

## Phase 5: User Story 3 - Words of a request without effect are named (P2)

**Goal**: field and warning. **Independent test**: part 3 of the script.

- [ ] T008 [US3] Test: a request with "tuba" and "violin", and a request in which every word is used; in tests/cli/small_messages.cmake; a plan that a (mock) model made gives no list, in tests/cli/studio/song/song_flow_check.cpp
- [ ] T009 [US3] `unused_words` and the warning in src/cli/studio/studio_song.cpp, with the field in the catalog row

## Phase 6: User Story 4 - The plan file of a fill says that it holds no fill (P2)

**Goal**: one sentence in the reply and in the help. **Independent test**: part 4 of the script.

- [ ] T010 [US4] Test: both files written, the plan file is the canonical old plan and `note` says so; the dry run has no note; the help has the sentence, in tests/cli/small_messages.cmake
- [ ] T011 [US4] `note` and the help line in src/cli/mgl_cli.cpp

## Phase 7: User Story 5 - A part of a score without music is named (P3)

**Goal**: an entry under what was not read. **Independent test**: part 5 of the script.

- [ ] T012 [US5] Test: a score of two parts of which one has no music, through `score-check` and `validate`; the whole score gives no such line, in tests/cli/small_messages.cmake
- [ ] T013 [US5] The entry `part_missing` in src/export/musicxml_import.cpp and its description in include/midigenesis/export/musicxml_import.h

## Phase 8: Polish

- [ ] T014 The five messages in docs/cli/README.md and docs/mgl/README.md, and the catalog files under tests/resources/generated/reference/, confirmed by the catalog tests
- [ ] T015 Planted faults outside the repository, one for each message: the message is not made. Each must make a named part of the script fail
- [ ] T016 Run the script red on a program from before the change and green after it, then the tests listed in quickstart.md
- [ ] T018 Compare the replies, exit codes and files of the good cases with those of a program from before the change; keep the log

## Dependencies

- T001 before every test. T003 before T004 and T005. In each story the test comes first.
- The stories touch different source files and can be written side by side; their tests share one script.

## Implementation Strategy

Story 1 and story 2 are about lost music, so they come first. Each story can be delivered alone.

## Phase 9: Convergence

- [ ] T019 Test the reasons "the source has no note of it there" and "its engine wrote no note", and a part that sounds only through the fill before the next section, in tests/cli/small_messages.cmake (all written: late keys, the fill, and a riser in a section of three bars), per FR-003 (partial)
- [ ] T020 Test that a request made from targets gives no list of unused words, in tests/cli/studio/song/song_flow_check.cpp (written), and that a fill that changes no note gives no sentence, in tests/cli/small_messages.cmake (written: a silent bass), per FR-004, FR-005 (partial)

## Phase 10: Convergence

- [ ] T021 A part of a score that is there but has no bar is named like one that is not there: `findPartsWithoutMusic` in src/export/musicxml_import.cpp; test: the score `hollow` in tests/cli/small_messages.cmake. Written, not yet built or run; per FR-006 (partial)
- [ ] T022 The planted fault planted-4264-part-without-bar.patch makes `cli.small_messages` fail at `score-check, hollow`, per FR-006 (partial)
