# Tasks: MG-4147 Approvals name the draft they came from, and the version shows it

**Input**: spec.md, plan.md, data-model.md, contracts/revision-draft.md · **Tests**: requested (each AC on the person's way,
with a planted fault). One test file: `tests/gui/test_mg4147_approval_draft.cpp` (runner `mg_studio_tests`, offscreen,
offline). Run folder for planted-fault logs: `C:/GIT/MidiGenesis-tmp/slot-4/mg4147/`.

## Phase 1: Setup

- [X] T001 Register the test in tests/qt/CMakeLists.txt: link `test_mg4147_approval_draft` with `mg_studio_cli`, timeout 300; backlog names `backlog.mg_4147.ac01` (approveNamesDraft partialNamesDraftEdited), `.ac02` (commandsShowDraft), `.ac03` (reopenShowsSame), offscreen environment, RESOURCE_LOCK qt-offscreen

## Phase 2: User Story 1 - An approval remembers its draft (P1)

**Independent test**: slots `approveNamesDraft`, `partialNamesDraftEdited` (AC-1). Fixture: an attached StudioDocument in a
temporary folder, a seed song by the person, drafts stored by `orch::storeIngestedCandidate` with provenance role
`bass_specialist`, model `qwen-label`.

- [X] T002 [US1] Write slot `approveNamesDraft` (the document's Approve of a stored draft, the call the composer session's Approve makes: head metadata `draftSource` = the draft revision and hash, `editedBeforeApproval` false) and slot `partialNamesDraftEdited` (the candidate decisions panel's Accept part on a draft that adds notes in bars 3 and 5, bars 3-3 chosen: `draftSource` names the draft, `editedBeforeApproval` true) in tests/gui/test_mg4147_approval_draft.cpp
- [X] T003 [US1] Add `draftSource` (default none) to `DocumentBridge::commitEnvelope` and set `req.draftSource = candidate` in `acceptPartial` (include/midigenesis/workspace/document_bridge.h, src/workspace/document_bridge.cpp); pass the draft revision from `acceptStoredCandidate` (src/workspace/workbench_bridge.cpp)

## Phase 3: User Story 2 - The version shows its draft (P1)

**Independent test**: slot `commandsShowDraft` (AC-2).

- [X] T004 [US2] Write slot `commandsShowDraft` in tests/gui/test_mg4147_approval_draft.cpp: `studio revision show` of both approvals prints `draft` {revision, hash}, `draft_role` "bass_specialist", `draft_model` "qwen-label", `edited` false / true; `studio history list` rows of the two approvals carry the same four fields and the seed's row none
- [X] T005 [US2] Add the draft fields to `studio revision show` and `studio history list` and their output schemas in src/cli/studio/studio_branch.cpp ("`draft_role` left out when the draft's record cannot be read or names none; `draft_model` left out when none")

## Phase 4: User Story 3 - Still so after reopening (P2)

**Independent test**: slot `reopenShowsSame` (AC-3).

- [X] T006 [US3] Write slot `reopenShowsSame` in tests/gui/test_mg4147_approval_draft.cpp: capture both commands' output, destroy the document, attach a new one to the same folder (raw transcripts not kept), the output is byte-identical

## Phase 5: Polish

- [X] T007 Build `mg_studio_tests` only; run the new slots and the targeted areas (`test_candidate_decisions_panel`, selective acceptance, workbench and branch CLI tests)
- [X] T008 Planted faults (one build): (a) no draft on Approve → ac01 approve, ac02, ac03 fail; (b) no draft on partial → ac01 partial fails; (c) fields not printed → ac02 fails; restore, rebuild, all pass; logs in the run folder
- [X] T009 Record the FR/SC/AC table with file:line and test names in specs/4147-mg-4147-approvals-name-their-draft/tasks.md (converge)

## Dependencies

T001 first; US1 before US2 (the commands show what US1 stores) and US3. All test tasks share one file (sequential).

## Strategy

MVP is US1. Tests first, then code, one build, then one planted-fault build.

## Record (T007-T009, branch fix/mg-4146-4147-authorship)

Build: `mg_studio_tests` (Release, slot 4). Which tests ran on which commit (corrected after the reader's note):
8ba76b1be2: backlog.mg_4146.*, backlog.mg_4147.* and the targeted areas (test_ai_verbs_gui, test_candidate_flow_gui,
test_candidate_decisions_panel, test_composer_*, test_factory_ask, test_session_workspace, test_simple_mode): 24 of 28
passed; the 4 failures were this feature's own two new test slots (test2.log). 8412157d88 (tests only changed since):
backlog.mg_4146.ac06 and backlog.mg_4147.ac01, 2 of 2 (test4.log). Planted runs at 8412157d88 plus the switches: all 9
acceptance tests. Logs in MidiGenesis-tmp/slot-4/mg4147/. T008 as directed by the lead on 2026-12-23: all planted faults in
one build behind environment switches (MG_PLANT_<key>), one test run per switch, the patch reverted with no second build;
logs in MidiGenesis-tmp/slot-4/mg4147/planted/ (summary.txt, one log per switch; "none" passes 9 of 9).

| Id | Code (file:line) | Test (slot) | Planted fault, noticed by |
|----|------------------|-------------|---------------------------|
| FR-001 / AC-1 / SC-001 | src/workspace/workbench_bridge.cpp:128 (acceptStoredCandidate passes the draft) | ac01 approveNamesDraft | 4147A: approveNamesDraft, composerApproveNamesDraft, commandsShowDraft, reopenShowsSame |
| FR-002 / AC-1 / SC-001 | src/workspace/document_bridge.cpp:245 (acceptPartial) | ac01 partialNamesDraftEdited | 4147B: partialNamesDraftEdited, commandsShowDraft |
| FR-003 / AC-2 / SC-002 | src/cli/studio/studio_branch.cpp:310 (addDraft), :354 (revision show) | ac02 commandsShowDraft | 4147C: commandsShowDraft, reopenShowsSame |
| FR-004 / AC-2 / SC-002 | src/cli/studio/studio_branch.cpp:380 (history list) | ac02 commandsShowDraft | 4147C (as above) |
| FR-005 / AC-3 / SC-003 | the fields are read from the stored records only (studio_branch.cpp:310) | ac03 reopenShowsSame | 4147A, 4147C |
| FR-006 / SC-004 | old records unchanged; every AC above has its planted fault | all slots | 10 of 10 switches noticed (with MG-4146) |
| FR-007 / AC-1 | struck (reader round 2): this row named the test resumedOtherNotesNamesNoDraft, which no longer exists, and 4147F as noticed; FR-007 is proven by the round 2 tables below | see Record, round 2 | see Record, round 2 |
| FR-008 / AC-2 | src/gui/composer_session.cpp:50 (draftRole), :808 (saveCandidate with the role) | ac01 composerApproveNamesDraft | 4147E: composerApproveNamesDraft |
| Not covered | change walk approval (change_walk.cpp:199) has no window or command yet (spec, Not covered) | none | none |


## Phase 6: Convergence

- [X] T010 Remove the draft parameter that no caller passes since the composer fix, or record why it stays: `StudioDocument::approve(..., draftRevision)` (src/gui/document.h:143) and `DocumentBridge::approve(..., draftSource)` (include/midigenesis/workspace/document_bridge.h:63) per plan: steps 1-2 (unrequested)
  Done (reader round 2, 7b fault 1): the parameter stays and is used. approveRow passes the stored draft to
  `StudioDocument::approve` on the other path (efa0d16997), so after a lock set since, the approval still names its
  draft, read back as edited when the music differs. Red test lockThenUnlockNamesDraft (dfa261ba86).

## Record, round 2 (branch fix/mg-4146-4147-locks-merge: merge 8b73d2eeb7 with feat/locks-follow-up, fix 056eeacc6c)

Lock checks of the two ways Approve stores a change from the composer session's window (read from the code at
8b73d2eeb7; both are commits of kind approval by the person through `WorkspaceService::commit`):

| Check | doc_->approve (music shown) | exact path: acceptStoredCandidate (stored draft) |
|-------|-----------------------------|--------------------------------------------------|
| branch the session belongs to | document.cpp:530 requireOrigin; document_bridge.cpp:158 | document.cpp:770; document_bridge.cpp:169 |
| pending edits stored first | document.cpp:538 flushPending | document.cpp:772 flushPending |
| base token valid | document_bridge.cpp:159 | document_bridge.cpp:170 |
| stale version (base != head) | service.cpp:541 | service.cpp:541 (same code) |
| draft hash | none | workbench_bridge.cpp:123 loadStoredCandidate verifies the hash |
| locks may not change (track, note, chord, section, region keys) | service.cpp:558-596, lock_rule.cpp:118 | the same code |
| locked material unchanged (track, note, chord, section, region: orch::lockViolations) | lock_rule.cpp:124-131 ("change alters locked material") | the same code |
| the song's locks taken over by the change | composer_session.cpp approveRow: withLocksOf(song, change) | the same score, compared before the path is chosen (sameDraft compares the lock summary) |
| classic song (no folder) | document.cpp:552 checkPersonApproval | not reachable: the exact path needs a song folder |

No check is missing on the exact path; it also checks the draft's hash. It is taken only when the draft was stored on the
current version (approveRow: draft baseToken == songNow) and its music and locks equal the music shown. Setting any lock
is its own version (a lock_change commit: revisionToken() stores the pending edit first, document.cpp:140, and the service
accepts a lock change only as kind lock_change, lock_rule.cpp:118), so after a lock is set the exact path cannot be
reached; slot lockAfterDraftTakesOtherPath shows this for each lock kind, on a part the draft changes and on one it does
not, and checks that Approve gives the answer the song's own check of the music shown gives (stage, nothing stored).
Planted fault 4147H takes the exact path on the music alone (no version and lock comparison).


### Round 2 run (after the gate on main 5a4c65af3e, lead's build go)

Build: all targets, Release, slot 4, at e1a5989509 with the planted switches (build8.log); after the reconfigure that
registers slot lockAfterDraftTakesOtherPath in backlog.mg_4147.ac01, `mg_studio_tests` again at 2396c13eb3 with the
switches (build9.log, build10.log). 2396c13eb3 changes only the test file (the slot failed without any switch: the
one-track song had no untouched track; it now adds a second track, chords and a second section and requires each lock
kind on a changed part). An earlier run of the switches (planted2/) used the list of tests from before the reconfigure,
so ac01 did not run that slot; it is replaced by the run below.

Which tests ran on which commit: at 2396c13eb3 with the switches (switch code built in, every switch off), the 118 tests
of `locks-follow-up-regex.txt` plus `backlog\.mg_414[67]\.|test_mg414[67]`: 118 of 118 passed (t118.log). At the same
build, one run of the 9 acceptance tests (backlog.mg_4146.ac01..ac06, backlog.mg_4147.ac01..ac03) per switch
(planted3/, planted3-summary.txt): no switch, 9 of 9 passed. Then the 9 src files were reverted with `git checkout`
(no second build) and `git grep MG_PLANT_ -- src include` finds nothing. Logs in MidiGenesis-tmp/slot-4/mg4147/.

| Switch | Planted fault | Noticed by (failing slots) |
|--------|---------------|----------------------------|
| 4147A | acceptStoredCandidate passes no draft | ac01 approveNamesDraft, composerApproveNamesDraft, reopenAfterApprovalNotStale, resumedOtherNotesStoredAgain; ac02 commandsShowDraft; ac03 reopenShowsSame |
| 4147B | acceptPartial passes no draft | ac01 partialNamesDraftEdited; ac02 commandsShowDraft |
| 4147C | the draft fields are not printed | ac02 commandsShowDraft; ac03 reopenShowsSame |
| 4147D | approveRow never takes the stored draft | ac01 composerApproveNamesDraft, resumedOtherNotesStoredAgain |
| 4147E | every draft is stored with the role "composer", not its own | ac01 composerApproveNamesDraft |
| 4147F | approveRow does not compare the stored draft with the music shown (composer_session.cpp:697) | not noticed: 9 of 9 pass (see below) |
| 4147G | persist keeps an old draft (composer_session.cpp:944-955, the fix 056eeacc6c) | ac01 composerApproveNamesDraft, reopenAfterApprovalNotStale (ws.service.stale after reopening), resumedClosedReopenedCommitsShown ("the reopened session approved the old draft"), resumedOtherNotesStoredAgain |
| 4147H | the exact path on the music alone: no version and no lock comparison (composer_session.cpp:60, :695) | ac01 lockAfterDraftTakesOtherPath (track/touched: refused, but with "lock changes need kind lock_change; this change clears track:Bass" instead of the other path's message) |
| 4147F+4147G | both at once | the same four ac01 slots as 4147G, with the same messages |

4147F is not reached by any test at this tip: a draft on the current version always equals the music shown (persist
stores the shown music again, and 4147F+4147G fails exactly as 4147G alone). The comparison at :697 stays as a second
guard; whether it stays or goes is the lead's call (open). 4147H shows the lock still wins on the exact path (the
service refuses the lock change), but the person would see a different message and the slot fails on it.

lockAfterDraftTakesOtherPath, no switch: ran track, note, chord, section and region, each on a part the draft changes,
5 refused with the other path's code and message and nothing stored; not run (the session's change is the whole planned
song and leaves no part alone): the five untouched cases.

### T010 run

Build: mg_studio_tests, mg_core_tests, mg_qt_tests, midigenesis, midigenesis_ws and mg_evidence (Release, slot 4), at
1db4af9e55 with planted switch MG_PLANT_T010 (the other path passes no draft) in the working tree (build12-t010.log).
backlog.mg_4147.ac01 with the switch: fails at lockThenUnlockNamesDraft, "after a lock and its removal the approval
names no draft" (t010-red.log). Without it: passes, lockThenUnlockNamesDraft edited no (t010-green.log). The 118 tests
of the round 2 run: 118 of 118 passed (t119.log). Then src/gui/composer_session.cpp was reverted with `git checkout`
(no second build) and `git grep MG_PLANT_ -- src include` finds nothing. Logs in MidiGenesis-tmp/slot-4/mg4147/.
