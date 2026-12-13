# Tasks: What two versions each added stays separate when they are merged

**Input**: spec.md, plan.md, contracts/merge-numbers.md, data-model.md. Tests are written before the code of their phase.
Test file, where no other is named: `tests/core_standalone/workspace_selective_merge_check.cpp`.

## Phase 1: The numbers (foundation)

- [x] T001 Test `checkNewNumbersAreFollowed`: after a change of numbers the notes of the track, the mark, the engine record and the track
  list of a region lock have the new ones; nothing else changes (FR-004)
- [x] T002 Test `checkRememberedNumbersText`: written and read again; an entry that cannot be read counts as none (FR-008)
- [x] T003 `include/midigenesis/workspace/merge_numbers.h`, `src/workspace/merge_numbers.cpp`: change numbers in a copy of a version,
  write and read the remembered numbers, give numbers to new items

## Phase 2: Both added a track (US1)

**Independent test**: two versions with 8 and 6 new notes, merged both ways, have two tracks with 8 and 6 notes.

- [x] T004 [US1] Test `checkBothAddedATrack`, both directions: notes, bends, sound, mark, engine record with and without plans, no
  question (FR-001), old and new numbers (FR-003)
- [x] T005 [US1] Test `checkTrackMeetsNote`: track here and note there, and the other way round (FR-002)
- [x] T006 [US1] Test `checkChannelsOfAddedTracks`: lowest free channel; drums share; none free (FR-005)
- [x] T007 [US1] Test `checkOneSidedAdditionsStayAsTheyWere`: no new numbers and no entry in the song (FR-006)
- [x] T008 [US1] Test `checkAddedTrackOfAPartialMerge`: the chosen track means the one of the other version (FR-004)
- [x] T009 [US1] Test `checkAdditionsAgainstOracle`: 300 made-up pairs (SC-002)
- [x] T010 [US1] First step, channel, engine record in `src/workspace/selective_merge.cpp`; answers in `src/workspace/merge_conflicts.cpp`

## Phase 3: The same track (US2)

- [x] T011 [US2] Test `checkSameTrackInBoth`: added before the split; equal in everything; one note different (FR-007)
- [x] T012 [US2] Equal tracks keep their number in `src/workspace/merge_numbers.cpp`

## Phase 4: Merge again (US3)

- [x] T013 [US3] Test `checkMergeAgain`: the second merge in the same direction, back into the idea, through a third line, after a track
  was left out, with an unreadable entry (FR-008)
- [x] T014 [US3] Find and take over remembered numbers in `stageMerge`

## Phase 5: Candidates and finish

- [x] T015 [P] Tests for candidates: `tests/workspace/promotion_interference/promotion_interference_check.cpp` (the clash is found for a note with a
  new number) and `tests/core_standalone/selective_acceptance_check.cpp` (a note outside the selection after an earlier merge) (FR-009)
- [x] T016 `src/workspace/candidate_promotion.cpp`, `src/orchestration/selective_acceptance.cpp`: look notes up by the numbers of the merge
- [ ] T017 Compile the programs and the test objects; no warning
- [ ] T018 Hand trial with note counts, and old against new program for merges without double additions, in quickstart.md (SC-001, SC-003)
- [ ] T019 One sentence in `docs/guides/professional.md`
- [ ] T020 Run the tests. Deferred to the final test run.

## Order

Phase 1 first. Phases 2 to 4 one after another, they change the same files. T015 can be written at any time. Useful alone: phases 1 and 2.

## State (2026-12-13, 03:10)

Done: all tests (T001 to T009, T011, T013, T015) and the first version of the code (T003, T010, T012, T014, T016), committed as WIP.
Next: compile everything without warnings (T017: programs, `workspace_selective_merge_check`, `promotion_interference_check`,
`selective_acceptance_check`), hand trial with old and new program (T018), sentence in the guide (T019), then converge, the final commits
and the report. After that: MG-2072, 3538, 3056, 2999, 3545, 3544, 3547, one at a time.
