---
description: "Tasks for MG-5362"
---

# Tasks: Finished parts are kept when their combined draft can't be saved

**Input**: Design documents from `specs/5362-mg-5362-keep-merged-results/`

**Tests**: asked for by the order (red first). **Box rule**: a task is ticked only from a build or test log, with the source named, one box at a time by hand.

Not tasks, because no log can prove them: the ledger bind (the lead's), the owner's yes to W1 and W2, and the outside reader's answers to the two checklists.
The code (T004, T006 to T008) waits for the bind and the readers; W1 and W2 may be on the branch, but don't reach `main` before the owner's yes.

**Logs named at the boxes** (2026-12-30, Windows, in `closeout/`, with the start of their sha256):

- red log: `mg5362-red-6b10a8a7ae.log` (1ef75a992e0e383c), both new tests fail at 6b10a8a7ae, before the code;
- green log: `mg5362-green-d428291a87.log` (bfe76b022263cdb4), both pass at d428291a87;
- neighbours log: `mg5362-neighbours-d428291a87.log` (a7c99dab32a0c01b), the four unchanged tests pass at d428291a87;
- registration log: `mg5362-registration-d428291a87.log` (433f0a6df5809c59), arguments, pass text and TIMEOUT of the two tests;
- tip log: `mg5362-t013-tip-c10a10dad3.log` (5a6cef1ae6ba), both pass at c10a10dad3;
- before log: `mg5362-t013-before-6b10a8a7ae.log` (f045115a2770), both fail at 6b10a8a7ae with only the tip's `results_kept_check.cpp` (e9ea319d34cd) copied in.

T004, T008 and T014: the green log covers the code of T004 and T008; no log shows their comments, their line in the guide or T014's sentence. Those texts are closed by an independent
reader's report, `reads-5362.md` in `closeout/` (sha256 1c4d6bb626; third reading at 12e7f3d7a5, fourth at 33e6e4fded), under the owner's answer of 12-30 21:08 (`owner-answers-gate-17.txt`).

## Phase 1: Setup

- [x] T001 Add the core program `results_kept_check` (`tests/workspace/parallel_context/results_kept_check.cpp`) in `tests/workspace/CMakeLists.txt` with two tests: `core.parallel_results_kept`
  (argument `batch`) and `core.full_song_moved_draft` (argument `compose`), each with its own "OK" line as pass text and TIMEOUT 300. (Registration log, green log)

## Phase 2: Foundational

None. The two stories share only the file of T004.

## Phase 3: User Story 1 - A failed save doesn't cost the finished parts (P1)

**Goal**: no way out of a group without a joined draft loses a finished part.

**Independent test**: `ctest -R "^core\.parallel_results_kept$"`

- [x] T002 [US1] (Red log, green log) Red first in `tests/workspace/parallel_context/results_kept_check.cpp`, argument `batch`, with `MemoryWorkspaceStore` and local work functions, each case with `storeJobCandidates` off:
  - only the draft's write fails (`failNextCommitForTest`), three parts: error `ws.store.io`, the message ends with "; 3 of 3 finished parts were kept as candidates", and three candidates with the
    right role and notes are found after `WorkspaceService::open` on the same store;
  - the same with one more failed write at each candidate in turn (`failCommitAfterForTest`, SC-001): "2 of 3", the other two are there;
  - the draft can't be read when the group ends (a base snapshot whose branch name isn't in the song): the error of the read, "3 of 3";
  - two parts that fit and a third that overlaps, whose write fails, and a fourth part behind it: all that can be stored are stored;
  - every write refused (`setReadOnly`, set by the last work function): "0 of 3", the error of the first write;
  - one part: "; 1 of 1 finished part was kept as a candidate"; no finished part: the message is as before;
  - `reportNextCommitFailedForTest`: the draft is stored and the parts are too (a double is allowed);
  - `storeJobCandidates` on and the draft's write fails: as many candidates as parts, none twice.
- [x] T003 [US2] (Red log, green log) Red first in the same file: a work function moves the draft (a person's edit through `DocumentBridge`): `baseMoved`, no joined draft, the moved head is unchanged, every
  finished part is `merged` and names a candidate that can be loaded; `digest()` is equal for `storeJobCandidates` on and off.
- [x] T004 [US1] (Code: `core.parallel_results_kept` no. 970 Passed in the green log, C:/GIT/MidiGenesis-tmp/closeout/mg5362-green-d428291a87.log, sha256 bfe76b0222. Comments: independent reader, C:/GIT/MidiGenesis-tmp/closeout/reads-5362.md, sha256 1c4d6bb626, third reading at 12e7f3d7a5: "right, may be ticked") The helper and the ways out (a), (b) and (d) of plan.md, Design 1 to 3, in `src/orchestration/parallel_roles.cpp`; W1; the comments on `ParallelOptions::storeJobCandidates` and
  `runParallelBatch` in `include/midigenesis/orchestration/parallel_roles.h` say what is kept.

## Phase 4: User Story 2 - A draft that moved doesn't cost the finished parts (P1)

**Goal**: the parts are kept, and the compose doesn't call them written.

**Independent test**: `ctest -R "^core\.(parallel_results_kept|full_song_moved_draft)$"`

- [x] T005 [US2] (Red log, green log) Red first in `tests/workspace/parallel_context/results_kept_check.cpp`, argument `compose`: a short song (`FullSongOptions::request`) whose newest draft gets a person's edit when the stage
  "rhythm" starts (`onStage`): `outcome` is `incomplete`, `complete` false; the ranges of the moved group have `"reason": "draft_moved"`, `"paused": false`, `"code": "orch.parallel.base_moved"`;
  the later ranges `not_asked`; `stopped_at` is null; no review ran; the named draft's hash is the one of the draft's head, with the person's edit in it; written ranges and missing ranges
  together are the planned ones; the line for a person has W2 word for word. A mock provider for the last stage gets 0 requests.
- [x] T006 [US2] Way out (c) of plan.md, Design 3, in `src/orchestration/parallel_roles.cpp`: keep, fill in `candidateRecordHash`, go on with the report. (Red log, green log)
- [x] T007 [US2] (Red log, green log) `missing::kDraftMoved`, `FullSongReport::draftMoved` in `include/midigenesis/orchestration/full_song_workflow.h`; the counts, the end of the stages, the fresh draft and the review
  (plan.md, Design 5 to 7) in `src/orchestration/full_song_workflow.cpp`.
- [x] T008 [US2] (Code: `core.full_song_moved_draft` no. 971 Passed in the green log, C:/GIT/MidiGenesis-tmp/closeout/mg5362-green-d428291a87.log, sha256 bfe76b0222. The guide's line: independent reader, C:/GIT/MidiGenesis-tmp/closeout/reads-5362.md, sha256 1c4d6bb626, third reading at 12e7f3d7a5: "right, may be ticked") `missingReasonFor` and W2 in `src/orchestration/song_outcome.cpp`; one line with the new reason in `docs/cli/README.md`, in the list after "A song with a missing part is never called complete".

## Phase 5: User Story 3 - A normal compose stays as it is (P2)

**Goal**: nothing changes without a fault.

**Independent test**: `ctest -R "^(core\.(parallel_roles_standalone|parallel_role_context_stale|full_song_standalone)|backlog\.r8_198\.ac01)$"`, files unchanged.

- [x] T009 [US3] (Green log, neighbours log) In `tests/workspace/parallel_context/results_kept_check.cpp`, argument `compose`: the same short song without a fault: `complete`, as many candidates as the report has held-back parts, the number of drafts is the
  number of groups and the plan's draft, and two runs give the same final hash and the same report. The existing tests named above stay unedited.

## Phase 6: Polish

- [x] T010 (Red log, green log, neighbours log) Red run of `core.parallel_results_kept` and `core.full_song_moved_draft` on the code before T004 (the commit of T001 to T003, T005 and T009), then the green run of the tests in `specs/5362-mg-5362-keep-merged-results/quickstart.md`;
  both logs named here.
- [x] T011 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: core.parallel_results_kept no. 975, core.full_song_moved_draft no. 976 Passed, both with rows in tests/test-audit.tsv) Tests of the touched areas (`tests/workspace`, `tests/core_standalone`, and the command-line and assistant suites, whose compose shows the new reason) and `agent-ninja-product`; the renewed lists
  (`tests/test-audit.tsv` and the core-step list) in a separate last commit.
- [ ] T012 Plants P1 to P5 of `specs/5362-mg-5362-keep-merged-results/plan.md`, only after the owner's own yes; until then they stay unrun patches.

## Dependencies

T001 → T002, T003, T005, T009 (one commit, red) → T004 → T006 → T007 → T008 → T010 → T011. T012 waits for the owner.

## Parallel opportunities

None worth a second agent: the tests are one file, the code is three small files in one path. T008 can be written beside T006.

## Implementation strategy

US1 alone already ends the loss at a failed save, the fault that can happen today. US2 joins with it, because it uses the same helper. Merge with MG-4723 by hand if that joins first: both
touch the loop of `runParallelBatch`.

## Phase 7: Convergence

From closeout/converge-5362.md (outside reading of 12e7f3d7a5, findings F1 to F3).

- [x] T013 (Tip log, before log: the line is the same in both, final hash 7f340b6bfacf..., report b864d245a49e...) Print the final hash and the sha256 of the report of the compose without a fault in `tests/workspace/parallel_context/results_kept_check.cpp`, run it with the program of 6b10a8a7ae and with the
  tip's, compare them and name both logs per SC-003 (partial). The line is printed since the commit after 6c8dc87a56; the two runs (`quickstart.md`, "The same song as before") are done
- [x] T014 (independent reader, C:/GIT/MidiGenesis-tmp/closeout/reads-5362.md, sha256 1c4d6bb626, fourth reading at 33e6e4fded: "right as text, may be ticked") Say in `specs/5362-mg-5362-keep-merged-results/spec.md`, Edge Cases, that a move in a group without a fitting part is noticed at the next group that has one per FR-005 (partial)
- [x] T015 (Tip log) A case with a moved draft and a reached time limit in the same group in `tests/workspace/parallel_context/results_kept_check.cpp`: each range has its own reason and no review runs per Edge Cases (partial).
  Written: `checkDraftMovedAndTimeUp` (`batch`, with W1) and `checkComposeMovedAndTimeUp` (`compose`, with W2)
- [x] T016 (Before log: the missing parts are the first failed checks, the compose's error is printed; tip log) In `tests/workspace/parallel_context/results_kept_check.cpp`, count the stored parts before the sentence W1 in every case with a failed write, and print the error when the compose with a moved draft
  fails, so that a red run shows the loss itself (closeout/reads-5362.md, third reading, R1). Written after the logs of T002, T003 and T005; the runs of T013 are the first with it
