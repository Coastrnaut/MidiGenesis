# Tasks: Merging versions never loses notes of a removed or renamed track

Tests go into `tests/core_standalone/workspace_selective_merge_check.cpp` (CTest `core.workspace_selective_merge_standalone`).

## Phase 1: The question (foundation, US3)

- [x] T001 [US3] Write `checkOneQuestionPerTrack`: one conflict and no note conflict, in both directions; each kind of change (name,
  bend, changed, added and removed note); no question for an unchanged track; bars only; note counts in the texts (FR-001, FR-009,
  FR-010)
- [x] T002 [US3] In `src/workspace/selective_merge.cpp` find the tracks that one version removed and the other one changed, raise one
  conflict each and skip their notes; declare `isWholeTrackConflict` in `include/midigenesis/workspace/selective_merge.h`
- [x] T003 [US3] Add the number of notes to the texts in `src/workspace/merge_conflicts.cpp` (FR-010)

## Phase 2: Keep my track (US1)

- [x] T004 [US1] Write `checkKeepingATrack`: renamed and changed track, every answer, the removal with everything that belongs to the
  track, a note moved to another track, locks (FR-002, FR-003, FR-005, FR-006, FR-008)
- [x] T005 [US1] Write `placeWholeTrack` in `src/workspace/selective_merge.cpp`: the whole track of one version goes in or out

## Phase 3: Bring the other track back (US2)

- [x] T006 [US2] Write `checkBringingATrackBack`: renamed and changed track, every answer and a typed name, bends, sound, mark and engine
  record, numbers in use, a note that was moved before (FR-002 to FR-004, FR-006, FR-007)
- [x] T007 [US2] Use `placeWholeTrack` for the answers in `resolveConflicts`, and let marks and records come from the version that has the
  track (`src/workspace/merge_conflicts.cpp`, `setTrackFacts`)

## Phase 4: Finish

- [x] T008 Write `checkRemovedTracksAgainstOracle`: 300 made-up pairs of versions with a removed track (SC-002)
- [x] T009 Compile with warnings as errors; refresh the file counts in `tests/governance/repo_structure/module-edges.tsv`
- [x] T010 Hand trial with two versions of a small song, both directions, notes counted; the same merge without a removed track with the
  old and the new program (SC-001, SC-003); write it into `quickstart.md`
- [x] T011 Run the tests (quickstart.md). Deferred to the final test run. _[ran: core.workspace_selective_merge_standalone, core.workspace_merge_conflicts_standalone Passed in gate 4 (MG-1000 run 20261215T024320Z, f9c3f0e7d) and gate 6 (MG-1000 run 20261215T072418Z, 9deed70b4) test-product.log; ticked by the ledger helper after checking both logs]_

T002 before T005 and T007. Nothing runs in parallel: the tasks share three files. First useful step: Phases 1 and 2.

## Phase 5: Convergence

- [x] T012 [US3] In `src/workspace/selective_merge.cpp`, ask no question about a note that the changing version moved from the removed
  track to another track; it stays in that other track per FR-001, FR-005 (partial)
- [x] T013 [US1] Extend `checkKeepingATrack` and `checkBringingATrackBack` with that moved note, every answer per FR-001, FR-005 (missing)
- [x] T014 Correct the sentence about the order of tests and code in `plan.md` per plan: Constitution check V (contradicts)

## Phase 6: Convergence of amendment 001

- [x] T015 Ask about a removed track when the other version only moved one of its notes away, outside the merged bars, per A-004 (partial)
- [x] T016 Name locked tracks, notes and bars that nobody changed in A-005 per A-005 (partial)
