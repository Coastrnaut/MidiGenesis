# Tasks: Undo of a kept candidate never drops a later change without a word (MG-4132)

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d (C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4), tests no. 696, 701, 1167, 1763, 1790, 1791, 1807, 2057, 2058, 5256 and 5878 Passed. "night B4" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, block 3 (kept as reads-nightB4-fixed-1230b.md, sha256 b6de9111fb), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

**Input**: specs/4132-mg-4132-candidate-undo-sees-every-change/ (spec, plan, research, data-model, contracts)
**Tests**: requested (the lead's brief: a test on the person's way for each AC, with planted faults).

## Phase 1: Setup

- [X] T001 Read the store (src/generators/candidate_record.cpp), the flow's undo and record JSON (src/orchestration/candidates/candidate_flow.cpp, outside apply at 408-430) and the existing tests (tests/core_standalone/candidate_record_check.cpp, tests/core/test_candidate_flow.cpp, tests/gui/test_candidate_flow_gui.cpp); note today's record text for AC-4 in research.md

## Phase 2: Foundational (shared with MG-4133)

- [X] T002 Declare `songChanges`, `songChangeText`, `songContentHash` and `CandidateRecord::resultContent` in include/midigenesis/generators/candidate_record.h (contract: contracts/candidate-store-whole-song.md; kinds in the fixed order "notes, articulation, controllers, tempo or metre, key, sections, chords, tracks, locks, other"; T020 adds "plan" and "intent constraints")
- [X] T003 Implement them in src/generators/candidate_record.cpp; `recordText` writes `result-content <hash>` after `removed` only when resultContent is set

## Phase 3: User Story 1 - Undo refuses when the song changed after Apply (P1)

**Goal**: Undo after a later change of tempo, controller, articulation, section or lock is refused with `candidate.stale`, the reason names the kind, the song keeps the change; Undo without a later change works.
**Independent test**: the Kept candidates tab offscreen, one case per kind.

- [X] T004 [P] [US1] Core cases in tests/core_standalone/candidate_record_check.cpp: songChanges names each kind alone (notes, articulation, controllers, bend, tempo, metre, key, section, chord, track, each lock kind, metadata as other) and is empty for an id-counter-only change; store undo refused per kind with the kind in the message; undo after Apply works; undo of a never-applied candidate keeps today's words
- [X] T005 [P] [US1] New offscreen test tests/gui/test_candidate_every_change_gui.cpp (CandidateFlowPanel, the Kept candidates tab's widget): apply a candidate, then commit a tempo, controller, articulation, section or lock change (five cases), press Undo: refused, status "Refused (candidate.stale)" with the kind word, the head unchanged; without a later change Undo restores the base
- [X] T006 [US1] CandidateStore::undo in src/generators/candidate_record.cpp uses `songChanges(result, current)`: "the song changed after Apply (<kinds>)"

## Phase 4: User Story 2 - Apply uses the same rule (P2)

**Independent test**: a candidate whose base differs from the current song only in tempo; the check before Apply names tempo.

- [X] T007 [P] [US2] Core case in tests/core_standalone/candidate_record_check.cpp: check and reserve with the base token and a current song differing only in tempo (and only in a lock) give `candidate.stale` "the song changed after this candidate was made (tempo or metre)"; a token-only change keeps today's words
- [X] T008 [P] [US2] GUI case in tests/gui/test_candidate_every_change_gui.cpp: a second candidate kept before a tempo change; Apply in the tab is refused with the kind word
- [X] T009 [US2] CandidateStore::check in src/generators/candidate_record.cpp compares `songChanges(base, current)` and names the kinds; `candidate.altered` also when a set resultContent no longer matches the result (check and restore)

## Phase 5: User Story 3 - Records kept before still work (P2)

**Independent test**: today's record text and id for a notes-only candidate; a saved record without resultContent restores.

- [X] T010 [P] [US3] Golden in tests/core_standalone/candidate_record_check.cpp: a fixed notes-only candidate's recordText equals the literal text of today's format and its id is the SHA-256 of it
- [X] T011 [P] [US3] Case in tests/core/test_candidate_flow.cpp: a saved record written without resultContent (today's JSON) reopens, applies and undoes; a record with resultContent survives save and reopen with the same id
- [X] T012 [US3] Write `resultContent` only when set and read it as optional in src/orchestration/candidates/candidate_flow.cpp (flowCandidateToJson/FromJson; apply untouched; reload's stop-between-commit-and-confirmation rule at :272 stays: it also needs the head revision's reason to name "[candidate id]", which only the Apply commit writes, so equal note hashes of a controller-only candidate cannot mark it applied by mistake; a flow test covers it)

## Phase 6: Polish and proof

- [X] T013 Register tests: configure (new GUI file is globbed) and add dropped-tests rows if the governance table needs the new test name (tests/governance/gate_core_step/core-step-dropped-tests.tsv)
- [X] T014 Build `mg_core_tests` then `test_candidate_every_change_gui` and `test_candidate_flow_gui` (named one after another, -DSLOTS=6, -j 5); check the exe times are newer than the sources
- [X] T015 Run `^(core\.candidate_records|core\.candidate_flow|test_candidate_every_change_gui|test_candidate_flow_gui|core\.chart_patch|cli\.studio\.chart_patch)$` and the candidate tests of the touched folders (`candidate`); record results in research.md
- [X] T016 Planted faults P1 (undo by note hash), P2 (check by note hash, today's words), P4 (recordText always writes result-content): each makes its tests fail; reverted; clean rebuild passes; recorded in research.md R5
- [X] T017 Update contracts/candidate-store-whole-song.md if a word changed; write analysis.md (now converge.md; FR/SC/AC table with file:line)

## Dependencies

T001 -> T002 -> T003 -> (US1 T004-T006, US2 T007-T009, US3 T010-T012 in parallel by file) -> T013 -> T014 -> T015 -> T016 -> T017. MG-4133 shares T002/T003.

## Parallel examples

T004, T007, T010 are in one file (serial among them) but parallel with T005/T008 (GUI file) and T011 (flow test).

## Implementation strategy

MVP: US1 (no work lost on Undo). US2 and US3 follow in the same build.

## Phase 7: Reader's findings (2026-12-22, MidiGenesis-tmp/rechecks, by reading)

- [X] T018 Test on the person's way first: the studio window (MainWindow, 2 s save pause), Apply in the Kept candidates tab, edit a note, press Undo at once; then Apply with an edit pending, and Discard with an edit pending (tests/gui/test_candidate_every_change_gui.cpp editJustBeforeTheClickIsKept), per FR-007, SC-005
- [X] T019 CandidateFlowPanel::setBeforeWrite, called before confirmApply and undoSelected; not run when the edits cannot be stored (src/gui/candidate_flow_panel.*); wired in the studio shell as the compare dock (src/gui/studio_shell.cpp); panel case notRunWhenEditsCannotBeStored, per FR-007
- [X] T020 CandidateFlow::undo refuses and names a later change of the plan or intent constraints, comparing the head with what Apply wrote (src/orchestration/candidates/candidate_flow.cpp); cases in tests/core/test_candidate_flow.cpp beyondTheScore (with a change taken back before Undo) and the GUI case undoSeesConstraints, per FR-001, FR-002
- [X] T021 Planted faults P6 (the tab does not store pending edits first) and P7 (Undo compares only the score): each makes its tests fail; reverted; recorded in research.md
- [x] T022 (gate 32; night B4) Build mg_core_tests and mg_studio_tests, run `candidate|chart_patch|ai_verb|verbs`, update converge.md's table for FR-007 and SC-005
- [X] T023 With MG-4053: Undo leaves the plan text ("mgl.plan") out of the song check and names a changed one; tests on a song with its plan text (Undo at once, after a note edit, after a plan edit, applied by an older build) in tests/core/test_candidate_flow.cpp planText; trial merge with fix/recheck-studio-2 running test_mg4053_apply_detaches_plan; planted P9, per FR-001
- [X] T024 One shared step (StudioDocument::storePendingEdits, used through StudioShell::storePendingEdits) before Apply in the AI verbs tab, Approve in the Approvals tab, the kept candidates and the compare dock; tests applyStoresPendingEditsFirst and applyNotRunWhenEditsCannotBeStored (tests/gui/test_ai_verbs_gui.cpp), approvalStoresPendingEditFirst (tests/gui/test_approval_inbox_panel.cpp at panel level and tests/gui/test_journey_followups.cpp in the studio); planted P6, per FR-007
- [X] T025 A refused or failed save before an action stops it and keeps the edit in the window (reader round 2-d): the shared step uses the save's result; EditAutosave::setKeepOnRefusal (src/workspace/autosave.cpp) keeps refused steps pending on their own version in flush() and finishAsync(), and the head is not re-read under them (also in StudioDocument::flushPending); tests core.workspace_autosave_standalone checkKeepOnRefusal (stale on this thread and on the writer thread, locked, stored), and with a real refused save: test_candidate_every_change_gui refusedSaveStopsApply, test_ai_verbs_gui applyStoresPendingEditsFirst(refused), test_proof_e_gui applyStoresPendingEditsFirst (refused), test_journey_followups approvalStoresPendingEditFirst(refused), promoteStoresPendingEditFirst(refused), acceptPartStoresPendingEditFirst(refused); planted P11 (the result ignored) and P12 (keep mode off) as a patch outside the repository, per FR-007
- [X] T026 Tests first (reader round 2-e): tests/gui/test_refused_edit_stays.cpp, one row per way with a really refused save (Save, Retry save once and twice, Reject, Restore, Keep as alternative, Reject in the Approvals tab, Redo, reading the version, another branch, an earlier version, a copy, an archive, opening a project file, the compare dock's accept and fair pair, Undo of a kept candidate, a variant), Undo takes the edit out (changed elsewhere, locked), a save on its way; red on the commit before T027, per FR-007, SC-006
- [X] T027 StudioDocument::flushKeeping and notSavedWords, used by storePendingEdits, retrySave, followCommittedHead, flushAutosave and every other caller except undo(); EditAutosave keeps kept steps on every later refusal and clears only its own "Save failed" (src/gui/document.*, src/workspace/autosave.cpp); the status bar's words after a decision (src/gui/studio_shell.cpp, src/gui/mainwindow.cpp); the variant guard (src/gui/panels.cpp); core cases in checkKeepOnRefusal, per FR-007
- [ ] T028 Planted faults P13 to P18 as patches outside the repository, recorded in research.md R9; the targeted set green, per FR-007, SC-006

## Phase 8: Reader's findings of 2026-12-23 (round3-read-q.md)

- [ ] T029 Tests first: checkFailedThenRefused in tests/core_standalone/workspace_autosave_check.cpp (four rows: this thread and writer thread, the failed save started by a click and by the timer) and failedSaveThenRefusedByTheTimer in tests/gui/test_refused_edit_stays.cpp (a full disk, one more edit, another writer's version, the timer's save); red on today's code, with the log named, per FR-007, SC-007
- [x] T030 (gate 32; night B4) EditAutosave keeps the edits of a failed save as it keeps refused ones (`kept()`, `report()` in src/workspace/autosave.cpp and include/midigenesis/workspace/autosave.h); Undo releases only refused edits and the words fit the reason (StudioDocument::undo, notSavedWords in src/gui/document.cpp), per FR-007
- [x] T031 (gate 32; night B4) A selection proposal (src/gui/mainwindow.cpp acceptSelectionProposal) and Develop idea (src/gui/develop_idea_panel.cpp acceptProposal) name the unsaved edit and keep the proposal; rows "Accept a selection proposal" and "Develop idea: Accept" in tests/gui/test_refused_edit_stays.cpp (another writer's version), and proposalIsAcceptedAfterwards in the same file (the folder refuses the edit for its own sake: a pitch that MIDI doesn't have; the proposal is accepted after Undo has taken the edit out). The merge with integ/round3-small had dropped the last one; it was put back on 2026-12-23, per FR-007, SC-006
- [x] T032 (gate 32; night B4) Approve with a refused save: approveStopsWhenAnEditIsRefused in tests/gui/test_composer_session.cpp (the edit was kept before; it is first refused at Approve) and approveTriesTheSaveItself in tests/gui/test_refused_edit_stays.cpp (only the save attempt inside Approve stops it), per FR-007, SC-006
- [x] T033 (gate 32; night B4) In the merge with integ/round3-small: storeSong uses flushKeeping and names the edit (src/gui/document.cpp, MainWindow::notReplacedText); the row "Import another song", closingAsks and refusedEditIsNotCarriedIn in tests/gui/test_refused_edit_stays.cpp; the three rows of tests/gui/test_refused_edit_told.cpp by specs/3934-mg-3934-folder-refused-edit-told/amendments/001.md, per FR-007
- [ ] T034 Planted faults for T030 to T033 in the one patch of MG-4132 and MG-4265 outside the repository; each makes its tests fail; recorded in research.md R10, per FR-007, SC-006, SC-007
- [X] T035 One build and one test run of MG-4132 and MG-4265 together on the merged commit, with test_document_workspace, test_proof_e_gui, test_refused_edit_stays, test_refused_edit_told, test_song_not_replaced, test_composer_session, test_candidate_every_change_gui, test_ai_verbs_gui, test_journey_followups, core.candidate_records, core.candidate_flow and the chart patch tests; log and counts in research.md R10 -> done: MG-4132 and MG-4265 together on one commit: the 16 tests named here (test_document_workspace, test_proof_e_gui, test_refused_edit_stays, test_refused_edit_told, test_song_not_replaced, test_composer_session, test_candidate_every_change_gui, test_ai_verbs_gui, test_journey_followups, core.candidate_records, core.candidate_flow and the chart patch tests) all passed; counts here instead of research.md R10 (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)

## Phase 9: Reader Y's findings of 2026-12-23 (read-y-edits.md; US4, not built yet)

**Goal**: Undo as the first click costs only the last edit; what this feature doesn't cover is said openly.
**Independent test**: three waiting edits, another writer's version, Undo once and once more.

- [x] T036 (gate 32; night B4) [US4] checkUndoTakesOnlyTheLast in tests/core_standalone/workspace_autosave_check.cpp: this thread and the writer thread, three edits, another writer's version; only "third" goes, "first; second" stay on their own version, no version is written; taken out one after another; a lock refusal still takes all back; a save that goes through is stored, per FR-007, SC-008
- [x] T037 (gate 32; night B4) [US4] firstUndoTakesOnlyTheLast in tests/gui/test_refused_edit_stays.cpp (the studio window: the words name "louder" as taken back and "softer; title" as still unsaved; the next Undo takes those out), and row "undo" of anotherWriterTakesEditsBack in tests/gui/test_refused_edit_told.cpp by specs/3934-mg-3934-folder-refused-edit-told/amendments/002.md, per FR-007, SC-008
- [x] T038 (gate 32; night B4) [US4] EditAutosave::setKeepWhenStale and takeBackLast (include/midigenesis/workspace/autosave.h, src/workspace/autosave.cpp), StudioDocument::stepHistory and takeBackLastEdit (src/gui/document.cpp, src/gui/document.h), per FR-007
- [ ] T039 Planted faults P24 (Undo as the first click runs the ordinary save) and P25 (all waiting edits go) in C:/GIT/MidiGenesis-tmp/spec-handover/planted-4132-4265-2.patch, which replaces planted-4132-4265.patch; each makes its tests fail; recorded in research.md R11, per SC-008
- [x] T040 (night B4: professional.md:166-186) docs/guides/professional.md, "Versions and branches": what happens to an edit when its save is refused or fails, and when it can be lost, per FR-007
- [ ] T041 The limits that stay are named with their owner in spec.md: logging off and shutting down (MG-4370), a song opened on a full disk (MG-4349); checked against docs/guides/professional.md by reading, per FR-007

Order: T036, T037 -> T038 -> T039 -> T034, T035 (the joint build and run). T040 and T041 are texts and wait for nothing.
