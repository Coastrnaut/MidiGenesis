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
- [x] T017 Compile the programs and the test objects; no warning
- [x] T018 Hand trial with note counts, and old against new program for merges without double additions, in quickstart.md (SC-001, SC-003)
- [x] T019 One sentence in `docs/guides/professional.md`
- [x] T020 Run the tests. Deferred to the final test run. _[ran: core.workspace_selective_merge_standalone Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

## Order

Phase 1 first. Phases 2 to 4 one after another, they change the same files. T015 can be written at any time. Useful alone: phases 1 and 2.

## State (2026-12-13, 03:15)

Done: T001 to T019; the tests are written and compiled, not run. Next: converge, the final commits and the report. After that: MG-2072,
3538, 3056, 2999, 3545, 3544, 3547, one at a time.

## Phase 6: Convergence

- [x] T021 Test, then code: a chosen track of a partial merge means only the track of the other version, not another track that has this
  number here (`checkChosenTrackAfterTwoMerges`, `src/workspace/selective_merge.cpp`) per FR-004 (contradicts)
- [x] T022 Write the sentence in `docs/guides/professional.md`; T019 was ticked too early per plan: guide (missing)

## Phase 7: Convergence of amendment 001

- [x] T023 Test, then code: a track that was left out of a merge and kept its number does not lose it to a third version
  (`checkLeftOutTrackThenThirdVersion`, `src/workspace/merge_numbers.cpp`) per FR-008 and A-003 (partial)
