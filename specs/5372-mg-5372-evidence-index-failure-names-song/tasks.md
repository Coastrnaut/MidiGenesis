# Tasks: A song that can't be entered in the index ends the run and is named

**Input**: [plan.md](plan.md), [spec.md](spec.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/messages.md](contracts/messages.md)

A task box is ticked only from a build or test log (tick rule). Tests are committed before the code.

## Phase 1: Setup

- [ ] T001 Register backlog.mg_5372.ac01_evidence_names_song (harness case index_failure) in tests/evidence/CMakeLists.txt, and ac02_real_names_song and ac03_same_second_folders (slots of fsc_records) in
  tests/qt/CMakeLists.txt

## Phase 2: Shared base

None: the two programs share no code of this feature.

## Phase 3: User Story 1, an evidence run says which song isn't listed (P1)

Independent test: backlog.mg_5372.ac01_evidence_names_song.

- [ ] T002 [US1] Case index_failure in tests/r6/r7/run_harness.cpp: a song kept by the analysis, a song kept from a studio call, a song that can't be copied, a file beside the song that can't be copied; exit 5, reason, song file, count, attempts line
- [ ] T003 [US1] keepSong in tools/evidence/run_steps.cpp: checked append, checked copy, the technical failure (contracts/messages.md), the count only after the rows are written

## Phase 4: User Story 2, a real-model run names the song too (P1)

Independent test: backlog.mg_5372.ac02_real_names_song.

- [ ] T004 [US2] Slot indexFailureNamesSong in tests/qt/fs/fsc_records.cpp: a full disk at the index, an index that can't be opened, the row of the records file; messages, exit 3, files, no further request
- [ ] T005 [US2] SongKeeper::keep and addSource in tests/tools/real_validation.cpp: files first, one checked append, the song in the message and in the last line

## Phase 5: User Story 3, two runs of the same second (P2)

Independent test: backlog.mg_5372.ac03_same_second_folders.

- [ ] T006 [US3] Slot sameSecondFolders in tests/qt/fs/fsc_records.cpp and the test entry songsRunFolder in tests/tools/real_validation.h: 50 rounds, 8 starts each; 200 rounds of two starts without the folders above; a folder that is there; a parent that can't be made
- [ ] T007 [US3] The run folder in one step in tests/tools/real_validation.cpp; the folders above it also when another run is making them

## Phase 6: Finish

- [ ] T008 Red log at the test commit and green log with the code, for the lines of quickstart.md
- [ ] T009 Rows for the new tests in tests/test-audit.tsv, written by the build that joins the branch
- [ ] T010 The owner's yes to the new words of contracts/messages.md before the feature joins

## Dependencies

T001, T002, T004, T006 (one commit) before T003, T005, T007. T005 and T007 touch the same file and go one after the other; T003 can go beside them. T008 to T010 last.
The first story alone is already useful.
