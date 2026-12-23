# Tasks: A draft that locks something can be merged (MG-4155)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lock-left-out.md
**Tests**: requested (AC per door, planted fault).

**CTest regex**:
`^ws\.mg4155_|^ws\.merge_song_parts$|^core\.workspace_selective_merge|^core\.workspace_merge_conflicts|^mcp\.r6_promote_merge$`

**Planted fault** (the test runs it, as an extra check):
- PF-1 "today's preview": the test stages the fixture merge, then puts the draft's lock back into `proposed` (what
  `mergeEnvelopes` did before this feature). It runs the same agreement check, which must report "preview clean,
  apply refused (ws.service.locked)". Then the real staged merge must report agreement.

## Phase 1: Setup

- [X] T001 Create `tests/merge_faults_r7.cmake` and include it from `tests/CMakeLists.txt` next to line 136
  (`workspace_alternatives.cmake`).

## Phase 2: Foundational

- [X] T002 In `src/workspace/selective_merge.cpp`, add `keepLocksOfCommon(StagedMerge& out)` in the anonymous
  namespace, called right after `separateChannels(...)` (:569), using the contract rules:
  - tracks and notes by number, chords by `start`, sections by `startBar`;
  - for an item with a common counterpart whose `locked` differs, set it back to the common flag;
  - for a new item with `locked == true`, set `false`;
  - name `lock:<kind>:<identity>` with `lock_not_merged`; name nothing when the current flag equals the draft's flag
    (a lock is yes/no, so there is no both-changed case);
  - recompute `out.incoming.locks = orch::lockSummaryOf(out.incoming.score)`.
- [X] T003 Update the MergeLeftOut comment in `include/midigenesis/workspace/selective_merge.h:69-71` (new part
  `lock:<kind>:<identity>`).

## Phase 3: User Story 1 + 2 - preview agrees, lock named (P1)

- [X] T004 [US1] Write `tests/core_standalone/mg4155_draft_lock_merge_check.cpp` (mg_core, MemoryWorkspaceStore). Fixture:
  1. main with Bass and Lead;
  2. branch `draft` (BranchKind::Draft) where the person commits kind LockChange: Bass locked;
  3. then a ManualEdit there: a Lead note +2.

  Case 1 (AC-1): `runMergeAction` preview (apply false) has no conflicts. Apply with the preview's token stores a
  version: bass unlocked, lead note +2. Includes PF-1.
- [X] T005 [US2] Same file, case 2 (AC-2), on `mergeEnvelopes` directly:
  - a draft that locks a note, a chord and a section → each named once and the other changes taken;
  - the unlock of a target-locked track → named, and the lock stays;
  - a new locked note → arrives unlocked and is named;
  - both locked the same → nothing named;
  - the song locked it and the draft changed the flag back (same as common) → nothing named;
  - a draft whose only change is a lock → the lock is named, nothing is taken, and apply is not refused with
    `ws.service.locked`.

## Phase 4: User Story 3 - doors (P2)

- [X] T006 [US3] Same file, case 3. One fixture, merged through `runMergeAction` (command line and studio branch
  family) and through `stageMerge` + `commitMerge` on the person's `DocumentBridge` (studio window). It is also promoted:
  an assistant candidate saved from the draft's head by `saveCandidate`, then `runMergeAction` with promote. The common
  version is the fork point, so the draft's lock is a difference there too. Equal score
  hashes; the same `left_out` names the lock.
- [X] T007 [US3] Write `tests/core_standalone/mg4155_draft_lock_mcp_check.cpp` (links mg_mcp; harness as in
  `tests/core_standalone/r6_mcp_promote_merge_check.cpp`): `song.merge` preview, then apply. It stores the same score hash
  as case 3, and `left_out` holds `lock:track:<n>`.

## Phase 5: User Story 4 - target lock protects (P1)

- [X] T008 [US4] Same file as T004, case 4: main's Bass locked, the draft changes a Bass note → the preview has a
  `locked` conflict, apply is refused with `ws.merge.conflicts`, and main is unchanged.

## Phase 6: Registration and checks

- [X] T009 Register in `tests/merge_faults_r7.cmake`:
  - `ws.mg4155_draft_lock_merge`: mg_core, PASS "mg4155_draft_lock_merge_check: OK";
  - `ws.mg4155_draft_lock_mcp`: mg_mcp, PASS "mg4155_draft_lock_mcp_check: OK".
- [X] T010 After the gate: build only the targets (`mg_core_tests`, `midigenesis_ws`) through the token, `-j 5`. Run the
  regex through the test pool. (met: built and run by the gate on 2545c2dbc6, not by a token run: ws.mg4155_draft_lock_merge,
  ws.mg4155_draft_lock_mcp, ws.merge_song_parts, core.workspace_selective_merge_standalone,
  core.workspace_merge_conflicts_standalone, mcp.r6_promote_merge passed, judged by the independent reader 2026-12-23)

## Dependencies

T001 → T002 → T004..T008 → T009 → T010. T003 runs with T002.

## Strategy

One feature, about 2 h, no split.

## Phase 7: Convergence

- [X] T011 In `keepLocksOfCommon` (`src/workspace/selective_merge.cpp:539-595`), give every incoming track, note, chord and
  section that also exists in the current version the current version's lock flag (the common flag only for an item the
  current version does not have, `false` for a new one), and keep the naming rule as it is. Today the common flag is put
  back, so when the song unlocked an item that the draft also unlocked and changed, the both_changed answer "take the
  draft's" brings the common lock back and the apply is refused. Add the case to `checkNamed` in
  `tests/core_standalone/mg4155_draft_lock_merge_check.cpp` (resolve the conflict with the incoming answer, commit,
  stored and unlocked), with a planted fault that restores the common flag and must give the refusal, per FR-002 (the
  answer clause) and Clarification Q2 (partial)
- [X] T012 In `checkDoors` of `tests/core_standalone/mg4155_draft_lock_merge_check.cpp`, check the promotion door's score
  against the other doors: promote a candidate equal to the draft's head, or compare the promoted score with the
  action's score plus the candidate's one velocity change, per SC-003 (partial)

## Phase 8: Reader's findings (2026-12-22, C:/GIT/MidiGenesis-tmp/rechecks/q-read-saving.md)

- [X] T013 The answer "take base" brought the common version's lock flag back (merge_conflicts.cpp, the TakeBase value is the
  common one as it is), so a clean merge was refused at commit with ws.service.locked, against FR-002. `resolveConflicts` now
  gives every item of the result the current version's lock flag (`keepSongLockFlags`, a new item unlocked). Test first, on the
  studio window's way (stageMerge, resolveConflicts, commitMerge on the DocumentBridge): `checkAnswerKeepsSongFlag` runs both
  take_incoming and take_base, each with PF-2 (the common flag planted back must be refused) per FR-002
