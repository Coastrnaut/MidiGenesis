# Converge: MG-4112 (speckit-converge, 2026-12-23, slot 7, after the combined targeted run of this slot)

Outcome: converged; tasks.md unchanged (no Convergence phase). Checked 7 FR, 4 SC, 6 acceptance scenarios (US1 AC1-3,
US2 AC1-2, US3 AC1), 8 edge cases, the plan's touch-points and constitution I-VII. Judged by reading the code of
combo/slot7-r2 (fix/recheck-studio-2 for these files); no script. Evidence: the combined run of 2026-12-23 in slot 7
(backlog.mg4112.ac01_accept_on_command_line, ac01_branch_merge, ac01_accept_in_studio and ac02_plan_conflict_core pass;
log C:/GIT/MidiGenesis-tmp/slot7-t1.log); the planted faults, one plant build of 2026-12-23 in slot 7 (patch C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-all.patch, results and logs in C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-run/plants.txt and plants-<switch>.log; the sources were restored afterwards and `git grep MG_PLANT_ -- src include` finds nothing): MG_PLANT_MG4112 fails 4 of 4 backlog.mg4112 tests, MG_PLANT_MG4112_RECORD fails ac01_accept_in_studio. The independent reader (round 2, D) accepted it.

| Item | Met by (code / test) | Evidence | Gap |
|------|----------------------|----------|-----|
| FR-001 | src/workspace/selective_merge.cpp:821-834 (`planOf`: each side's key is "none" or the plan's hash; attached or detached does not count; a conflict only when the incoming key differs from base and current) | ac02 core cases (a) and (d): no plan question; (b), (c): one plan conflict | none |
| FR-002 | the same rule in the proposal acceptance (src/cli/studio/studio_proposals.cpp:265-278, the accept path through the merge) | `acceptOnCommandLine`: dry run without plan conflict, then exit 0 and a new head | none |
| FR-003 | src/workspace/envelope.cpp:251-253 (MG-4053's rule: changed music detaches the plan with its reason) | `acceptOnCommandLine`, `branchMerge`: `planState` detached; `acceptInStudio`: `planStatus().state` detached | none |
| FR-004 | selective_merge.cpp:834 (`plan_not_merged`, never a merged plan) | ac02 (b), (c): the single question, reason text "Plans are never merged; the target keeps its plan.", only keep_current, commit refused `ws.merge.conflicts`, head unchanged | none |
| FR-005 | studio_proposals.cpp:270-273 (accepted event on the command line); src/gui/document.cpp:955 and :966 `recordProposalAccepted` (the window writes the same accepted record) | `acceptOnCommandLine`: listed accepted 1, staged 0; `acceptInStudio`: staged gone, accepted with `accepted_revision` = the new head and the staged fields kept | none |
| FR-006 | stale: the existing base check (`ws.service.stale`); locked: envelope.cpp:248-250 (`ws.envelope.locked`), unchanged by this feature | `acceptOnCommandLine`: stale base exit 7, `ws.service.stale`, head unchanged; locked by reading (existing lock tests, no change here) | none |
| FR-007 | tests/gui/test_mg4112_part_accepted_with_plan.cpp: the studio command line run in process and the studio window offscreen, on song folders the test makes | the three studio slots | none |
| SC-001 | as FR-002 (proposal acceptance), `branchMerge` (branch merge), `acceptInStudio` (promotion in the window) | 3 of 3 ways without plan conflict | none |
| SC-002 | as FR-003, FR-005 | detached in each way; accepted in the list | none |
| SC-003 | as FR-004 | ac02 (b), (c) | none |
| SC-004 | the planted faults MG_PLANT_MG4112 (selective_merge: the attached/detached state counts again) and MG_PLANT_MG4112_RECORD (the window writes no accepted record) | MG_PLANT_MG4112: ac01_accept_in_studio, ac01_accept_on_command_line, ac01_branch_merge and ac02_plan_conflict_core fail; MG_PLANT_MG4112_RECORD: ac01_accept_in_studio fails | none |
| US1 AC1-3 | `acceptOnCommandLine`, `acceptInStudio`, `branchMerge` | as SC-001 | none |
| US2 AC1-2 | ac02 (b) incoming only, (c) both sides | as FR-004 | none |
| US3 AC1 | as FR-005 | the list assertions | none |
| Edge: current side detached, incoming attached; both detached | the key ignores the state (:829) | ac02 (a) and (d) cover a detached side; both detached by reading | none |
| Edge: incoming has no plan, base had one | key "none" differs from base's hash: a conflict (:829, :834) | by reading | none |
| Edge: locked material, stale head | as FR-006 | as FR-006 | none |
| Edge: same music as current | MG-4053's rule keeps the plan attached (envelope.cpp:251) | MG-4053 `sameMusicStaysAttached` | none |
| Edge: keep_current workaround | the only answer of the plan question | ac02 (b), (c) | none |
| Edge: target compiled another plan, branch only detached its plan | no conflict; the target keeps its plan | ac02 (d) | none |
| Edge: dry run | the dry-run path writes nothing | `acceptOnCommandLine`, `branchMerge` dry runs: no plan conflict, then the real run | none |
| Constitution I (mg_core Qt-free), III (locks and stale refused) | selective_merge.cpp is in the workspace core; ac02 links only mg_core | ac02; FR-006 | none |


## Round 3 (reader K, C:/GIT/MidiGenesis-tmp/rechecks/round3-read-k.md), at combo/slot7-r2

Results are filled in from the round-3 run (logs in C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/round3/: targeted-clean.log, neighbours-clean.log, plant-<switch>.log, plants.txt). Run 2026-12-23 on combo/slot7-r2 b96424f2be: clean build rc=0, targeted 79 of 79, neighbours 66 of 66, five plants each red only where expected, restored build rc=0, `git grep MG_PLANT_` rc=1.

| Point | Met by (code / test) | Evidence | Result |
|---|---|---|---|
| FR-005: the person is told when the accepted record is not written | src/gui/document.cpp:979 (acceptPromotion keeps the note), src/gui/mainwindow.cpp:2766 (the status after the promotion adds it) | ac04 recordNotWrittenTold (tests/gui/test_mg4112_part_accepted_with_plan.cpp:195): a test seam fails the record; the version is stored, the status says "still listed as staged" with the code, the list shows staged | pass at that commit: ac04 passed (targeted-clean.log). Since MG-2901 the list shows the proposal as accepted all the same, because the version names it; see Round 4 |
| SC-004 plant | the window drops the note: C:/GIT/MidiGenesis-tmp/spec-handover/nf3-plants-2026-12-30/planted-4112-note-dropped.patch (it replaces the switch MG_PLANT_MG4112_NOTE, which is no longer in the code) | ac04 red expected at "the proposal is listed as accepted all the same" | **open**: not run on today's code. The run of 2026-12-23 (b96424f2be, plants.txt) was red for the older sentence "still listed as staged", which the window no longer says |
| Edge (spec.md): the record cannot be written | spec.md edge case and FR-005 second sentence | text | done (T014) |

## Round 4: requirements added after round 3 (read 2026-12-30 at f105d2fe22, by the mending agent; not an independent reading)

| Item | Met by (code / test) | Test in the gate | Gap |
|---|---|---|---|
| FR-005, second and third sentence: listed as accepted although the record is not written, and for every way of promoting | src/cli/studio/studio_proposals.cpp (a proposal that a version names is listed as accepted, MG-2901) | `test_mg4888_rejected_everywhere` (`acceptedWhenPromoted`: `studio branch promote`, `midigenesis_ws promote --apply`, song.promote) | T026 waits for its run |
| FR-008, US4: locks don't count for the plan question; the target's plan and locks stay; the draft's own lock is named | src/workspace/selective_merge.cpp, src/workspace/merge_conflicts.cpp | `backlog.mg4112.locked_bars_merge_core` | none by reading |
| FR-009: a plan that the song has only as text counts | selective_merge.cpp (the key of the carried text) | `backlog.mg4112.locked_bars_merge_core`, `backlog.mg4112.locked_bars_merge_mgproj_*` | none by reading |
| FR-010: locking keeps the plan attached; a plan that leaves locked bars alone is applied | the plan apply path | `backlog.mg4112.plan_apply_locked_bars` | none by reading |
| FR-011: a refused song.merge or song.promote names each cause once, in the merge window's words | src/mcp/tools/song_workspace_tools.cpp (`refusedWith`) | `mcp.r6_promote_merge` (`checkConflicts`, `checkPromoteConflict`) | T027 waits for its run |
| SC-005: 6 of 6 cases with 0 plan questions | as FR-008, FR-009 | the six `backlog.mg4112.locked_bars_merge_<mgl or mgproj>_<never, before or after>` | none by reading |
| SC-006: a plan for other bars applied, one for locked bars refused | as FR-010 | `backlog.mg4112.plan_apply_locked_bars` | none by reading |
