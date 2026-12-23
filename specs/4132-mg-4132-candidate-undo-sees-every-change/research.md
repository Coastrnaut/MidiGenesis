# Research: MG-4132

## R1. What is compared

- **Decision**: the whole song except `nextId`, through its canonical JSON (`toJson(Composition)` with `nextId` set to
  0). Kinds are then named by field comparisons; a difference no kind explains is named `other`, so nothing is missed.
- **Rationale**: the JSON writer covers every stored field, including fields added later (fail closed); `nextId` moves
  when ids are handed out and is not content (spec Clarifications).
- **Alternatives**: a field list only (misses future fields); `Composition::operator==` (Composition has none, and it
  would include `nextId`).

## R2. Stored hashes and record ids (AC-4)

- **Decision**: `baseHash` and `resultHash` stay the note hashes (`canonicalEventHash`). `CandidateRecord` gains
  `resultContent` (SHA-256 of the result's canonical JSON without `nextId`), set only when the result differs from its
  base in a kind other than notes; `recordText` writes `result-content <hash>` after `removed` only when it is set.
  Saved records write `resultContent` only when set and read it as optional (empty when absent).
- **Rationale**: every record kept before this change has no such field, so its text, id and hashes are unchanged byte
  for byte; a notes-only candidate kept after the change also gets today's id. Candidates whose only difference is in
  controllers (MG-4133) or in notes plus controllers get distinct ids.
- **Alternatives**: a second hash for every record (changes the id of every new notes-only record, which the lead's
  hint G2 rules out); replacing `resultHash` (breaks every stored record).

## R3. Undo, check and their reasons

- **Decision**: `CandidateStore::undo` refuses with `candidate.stale` "the song changed after Apply (<kinds>)" when
  `songChanges(result, current)` is not empty; the not-applied case keeps today's words. `CandidateStore::check`
  compares `songChanges(base, current)`; a non-empty list gives `candidate.stale` "the song changed after this candidate
  was made (<kinds>)"; a token-only change keeps today's words. The store adds "; nothing was changed" as today.
  Integrity (`candidate.altered`) also checks `resultContent` when set, in check and restore.
- **Rationale**: one rule for Apply and Undo (AC-3); the token check stays, so nothing that is refused today is
  accepted.

## R4. The command line (AC-5)

- **Decision**: no command applies or undoes a kept candidate (MG-3590). The command line meets the shared rule where it
  keeps candidates: `studio chart patch` (stagePatch, tests/mgl/chart_patch_check.cpp). Reported to the lead as an open
  point (spec Clarifications).

## R5. Planted faults (filled in at implement)

- P1: Undo compares note hashes only (today's check) -> the five AC-1 cases must fail.
- P2: check compares note hashes only and gives today's words -> the AC-3 reason case must fail.
- P4: `recordText` always writes `result-content` -> the AC-4 record text golden must fail.

## R6. Results (implement, 2026-12-22)

- Build: `mg_core_tests` and `mg_studio_tests` (the GUI tests are object libraries linked into that runner; the core
  checks into mg_core_tests), named one after another, `-DSLOTS=6 -j 5`; both exes newer than the last source change.
- Targeted run `ctest -R "candidate|chart_patch|ai_verb|verbs"`: 47 of 47 pass (log
  MidiGenesis-tmp/slot6-4132-4133-clean.log), among them core.candidate_records, core.candidate_flow,
  test_candidate_every_change_gui, test_candidate_flow_gui, core.chart_patch, cli.studio.chart_patch, mcp.chart_patch.
- Found while testing: a lock change reaches the song only through the lock path (`ChangeKind::LockChange`; a manual
  edit that changes locks is refused by the service), so the GUI lock case commits it that way. The chart's stored text
  and its hashes (`mgchart.` metadata) follow every chart edit; they now count as "other" only when nothing else differs
  (data-model.md), so a chart edit reads "notes" or "controllers", and a chart text change alone still reads "other".
- Command line (AC-5): no command applies or undoes a kept candidate; `studio chart patch` keeps candidates under the
  shared rule (cli.studio.chart_patch). Open point for the lead (R4).
- Planted faults (logs MidiGenesis-tmp/slot6-plantA.log, slot6-plantB.log): P1 undo by note hash caught by
  core.candidate_records:321, core.candidate_flow:301 and test_candidate_every_change_gui (tempo undo not refused); P2
  check by note hash with today's words caught by applyUsesTheSameRule; P4 recordText always writing result-content
  caught by recordsKeptBefore (candidate_record_check.cpp:386); MG-4133's P3 and P5 caught too (its research.md). Reverted;
  clean rebuild 20:24 (exes newer than the sources), rerun of the targeted set pending.

## R7. Reader's findings: planted faults (2026-12-22)

Switches in the code (`#define` placed by the planting script, reverted with `git checkout -- src`):

| Fault | Switch | Caught by |
|-------|--------|-----------|
| P6: the shared step stores nothing (StudioShell::storePendingEdits) | MG_PLANT_4132_NO_STORE | test_candidate_every_change_gui editJustBeforeTheClickIsKept; test_ai_verbs_gui applyStoresPendingEditsFirst (log MidiGenesis-tmp/slot6-plantC.log) |
| P7: Undo ignores the plan and intent constraints | the beyondScore refusal skipped | core.candidate_flow beyondTheScore; test_candidate_every_change_gui undoSeesConstraints (slot6-plantD.log) |
| P8 (MG-4133): a store that cannot be opened leaves Apply on | the not-kept path skipped | test_ai_verbs_gui storeThatCannotBeOpened (slot6-plantC.log) |
| P9: the plan text stays in the song check | MG_PLANT_4132_PLAN_TEXT | core.candidate_flow planText, "(other)" for Undo at once (slot6-plantC.log) |
| P6 again, after the step moved into StudioDocument::storePendingEdits (2026-12-23) | MG_PLANT_4132_NO_STORE in document.cpp | editJustBeforeTheClickIsKept; test_proof_e_gui applyStoresPendingEditsFirst; test_ai_verbs_gui applyStoresPendingEditsFirst; test_journey_followups approvalStoresPendingEditFirst, promoteStoresPendingEditFirst, acceptPartStoresPendingEditFirst (slot6-plantP6.log) |
| P10: the Approvals line in studio_shell.cpp removed | the setBeforeWrite line deleted | test_journey_followups approvalStoresPendingEditFirst (slot6-plantP10.log) |
| P11: the shared step ignores the save's result (reader round 2-d; C:/GIT/MidiGenesis-tmp/spec-handover/planted-4132-P11.patch) | `flushPending` result dropped | all six refused-save tests: test_candidate_every_change_gui refusedSaveStopsApply, test_proof_e_gui applyStoresPendingEditsFirst, test_ai_verbs_gui applyStoresPendingEditsFirst(refused), test_journey_followups approval/promote/acceptPart (refused) (slot6-plantP11.log, on trial b12137716c) |
| P12: keep mode off, a refused save throws the edit away (planted-4132-P12.patch) | `setKeepOnRefusal(true)` removed | the same six tests (the edit is no longer pending) (slot6-plantP12.log) |

Without P6 the edit is still not lost (the step refuses because the edit is not stored), but the click is refused for
the wrong reason; storing first lets the song be judged with the edit.

## R8. Every way the studio writes a new version outside the editor (2026-12-23, read in full)

The pending edit of the document is lost when another writer stores first (src/workspace/autosave.cpp, the isRefusal
branch) or is stored on top of a write made on the document's own bridge. The list below is every writer reachable from
the studio, read in src/gui and the orchestration and workspace functions it calls.

Writes the person's song and stores first:
- Kept candidates Apply and Undo (candidate_flow_panel.cpp confirmApply, undoSelected): StudioDocument::storePendingEdits.
- AI verbs Apply (ai_verb_panel.cpp applyResult) and the brief editor's Apply in the same tab (brief_editor.cpp
  ProofEPanel::apply, offline and AI song): storePendingEdits, handed on by AiVerbPanel::setBeforeWrite.
- Approvals Approve and Revise (approval_inbox_panel.cpp decide): storePendingEdits.
- Compare dock, accept side B (compare_dock.cpp acceptOpened): storePendingEdits.
- Run controls, Promote draft (studio_shell.cpp promoter): storePendingEdits.
- Candidate decisions, Accept part (candidate_decisions_panel.cpp acceptPreviewed, wired in mainwindow.cpp):
  storePendingEdits.
- Variation browser Use (panels.cpp useCandidate): storePendingEdits (reading the version alone no longer throws a refused
  edit away, so it would otherwise be written along with the variant).
- Selection proposals (mainwindow.cpp acceptSelectionProposal), Develop idea, Register planner and the composer
  session's Approve (document approve); restored candidates (acceptStoredCandidate), workbench previews
  (acceptWorkbenchPreview), plan attach (commitPlan: workbench loadPlanText, MGL editor applyPlan), Merge from branch
  (commitMerge), Restore version (restoreVersion), Promote candidate in stage mode (acceptPromotion), Redo, Save, Retry
  save, saving a copy, exporting an archive, opening a project file, switching branches and following the stored head:
  each runs StudioDocument::flushKeeping first, the step inside storePendingEdits.
- Undo: flushPending without keep mode, on purpose: it is the way to take refused edits out (R9). As the first click under
  another writer's version it takes out only the last one (R11).
- Every edit through the document itself (apply, setComposition, loadSong: lock toggles, section, track and lane edits,
  inspectors, recording, generators, import, open, compose, new): the editor's own path.

Writes no version of the person's song (nothing to store first):
- Draft or session branches only: inbox stageResult (no button) and promoteRecovered (a new draft), the album loop,
  the brief editor's send, the composer session's saveCandidate, workbench previewOnWorkspace.
- Alternative branches only: Promote candidate as an alternative, Keep as alternative, arrangement template
  alternatives (stores first anyway), album tracks.
- A new workspace (no pending edits can exist): the AI new-song window, the quick start wizard, restoring a backup or
  importing an archive, the start screen.
- Records or events only: candidate reject and reinstate, inbox Reject and the replacement preview, fair pairs,
  context actions (held), inline corrections, revision requests, preferences and annotations, region instructions,
  provider handoff, role and run settings, session start, pause, resume and cancel, task conflicts, AI song flow
  adoption, brief and prompt drafts, storage budget and candidate cleanup.
- No song write: view preferences, backups, the factory views, Claude Code sends (no tools), the timeline compare.

Note: the kept candidates, AI verbs and approvals panels write "main"; the shared step stores the document's active
branch. On another branch the pending edit is on that branch and the write to main cannot discard it.

## R9. Until when a refused edit stays (reader round 2-e, lead 2026-12-23)

- Decision: one step, StudioDocument::flushKeeping, for everything the person clicks; edits kept once are kept by every
  later save too (EditAutosave::keptAfterRefusal), also by the timer's save after a further edit. Undo releases them.
- Rationale: the first repair kept the edit only for the click that was stopped. Retry save, Save and Reject ran the
  ordinary save, which throws a refused edit away. A further edit would have done the same when its timer ran.
- Never stuck: a kept edit on an older version is refused at every retry. Read in StudioDocument::undo before the repair:
  it already ran the ordinary save, which drops the refused steps and shows the newest stored version. The words now say so.
- "Save failed": the save tracker keeps a failure until the next stored version. EditAutosave remembers the failure it
  reported and clears exactly that one when its steps go (as CheckpointScheduler does for its own).
- Alternatives considered: a choice between the two versions, and keeping the edit after closing: MG-4259.
- Left for MG-4259: closing the window drops a refused edit without a question; an edit that the timer's save finds
  refused, with nothing kept before, is discarded as before; Undo takes out all unsaved steps at once. (Later changes: in the
  merge closing asks first, see R10; Undo as the first click takes out only the last step, see R11.)

Results and planted faults (filled in from the logs):

Built and run on 2026-12-23 in the build folder of slot 6. Each state's two test programs and their logs are kept in
C:/GIT/MidiGenesis-tmp/slot6-bins/<state>/ (run-<test>.log); all planted runs together: slot6-plants-4132.log.

- Before the repair (c75dcfef70, with the corrected test of 49957e6eb6; state red4132): test_refused_edit_stays 2 passed, 21
  failed. In 15 of them the edit was gone. In 5 (the compare dock's two rows, Undo of a kept candidate, Undo in the window
  twice) the edit had stayed and only the words about the way out were missing. In 1 the words said "(edit)".
- After it (49957e6eb6; state tip4132): test_refused_edit_stays 23 passed, 0 failed; core.workspace_autosave_standalone and
  test_studio_autosave (9) passed.
- Two tests were wrong at first and were corrected in 49957e6eb6: a save on an older version is refused before it asks for the
  database's write lock, so the test of a save under way uses a locked note; and putting a locked note back by hand doesn't
  help, because the refused step is still among the edits.

| Plant | Fault | Caught by |
|-------|-------|-----------|
| P13 | kept edits are kept only while a click's save runs, not by later saves | core.workspace_autosave_standalone (checkKeepOnRefusal) |
| P14 | Save and the candidate decisions run the ordinary save | whateverThePersonClicks: Save, Reject, Restore, Keep as alternative; rejectInApprovals |
| P15 | "Save failed" stays after the edit is gone | core.workspace_autosave_standalone; undoTakesItOut (both rows) |
| P16 | the label is read before the attempt | namesAnEditOnItsWay |
| P17 | Undo doesn't release kept edits | undoTakesItOut (both rows) |
| P18 | the variant browser doesn't store pending edits first | lockedEditIsNotCarriedIn: the wrong reason is shown; nothing is written there either, because the approval stores first too |

No studio test catches P13; the core check does.

The wider run on 49957e6eb6 (C:/GIT/MidiGenesis-tmp/slot6-ctest-4132.log): 326 of 329 passed. test_document_workspace
refusedSongIsNotAnnounced expected MG-1562's old way (Save brings the last song back); it is changed to the new rule and now
covers Save, Undo and the timer. workspace.switch_journey and backlog.cap_0290.ac01 ran programs that this build hadn't built
(mg_qt_tests, mg_evidence_g005).

## R10. Failed saves, proposals and other songs (reader round q, lead 2026-12-23)

- Found by the reader: after a failed save the window says "They are still in the window", but the edits were not marked as
  kept. One more edit started the timer, the timer's save was refused, and all of them were dropped without a word.
- Decision: a failed save keeps edits exactly as a refused one does (EditAutosave::report). There is one difference: Undo takes
  out only edits whose save was refused. An edit whose save failed can still be saved, so Undo tries that first.
- Alternative considered: keep failed edits only when a click started the save. Rejected: the promise is the same on screen
  when the timer's save failed.
- A selection proposal and Develop idea looked only at the code ws.service.stale, which a refused save has too. They then said
  that the song had changed, and the selection proposal was used up. Now they ask first whether an edit is still unsaved.
- Another song (import, compose, open): in the batch it is stored before it is shown (MG-3935), by a step that threw a refused
  waiting edit away with a notice. By the lead's ruling it stops instead and names the edit; the person saves it or takes
  it out, and tries again. The question before another song replaces an unsaved one is MG-4349.
- MG-3934 takes refused edits back on Redo, on an action and on Retry save. By the lead's ruling this feature wins there:
  specs/3934-mg-3934-folder-refused-edit-told/amendments/001.md.
- After MG-3931 the studio refuses an edit of locked music where it is made, so it never waits. In the merge the tests here that
  used a lock as the reason use another writer's version instead; the core check keeps the lock cases.
- On this branch alone, Approve in the composer uses up the proposal when a save stops it; with MG-3932 in the batch it goes on
  waiting. The composer test asserts that in the merge.

Planted faults, in the one patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-4132-4265.patch (made for the merged commit; one is
chosen by the environment variable MG_PLANT, which exists only in the patch). R11 names the patch that replaces it. P13 to P18
as in R9, and:

| Plant | Fault | Must be caught by |
|-------|-------|-------------------|
| P19 | a failed save doesn't mark the edits as kept (the lines before today's repair) | core.workspace_autosave_standalone (checkFailedThenRefused), failedSaveThenRefusedByTheTimer |
| P20 | Undo takes out edits whose save failed, too | failedSaveThenRefusedByTheTimer |
| P21 | selection proposal and Develop idea look only at the code | their two rows in whateverThePersonClicks, proposalIsAcceptedAfterwards |
| P22 | Approve runs the ordinary save | approveStopsWhenAnEditIsRefused(first refused at Approve), approveTriesTheSaveItself |
| P23 | storeSong runs the ordinary save | row "Import another song" |

Results: filled in from the log of the joint run (T034, T035).

## R11. Undo as the first click (reader Y, way 2, lead 2026-12-23)

- Found by the reader: two or three quick edits, another writer's version, and Undo as the first click took all of them back.
  The notice named them, but the person had asked for one.
- Decision: for this one save, EditAutosave keeps the steps when the answer is ws.service.stale (setKeepWhenStale), and
  takeBackLast then takes the last one out. The others are kept from then on by the rules of R9: named in the words, never
  written over the other version, taken out by the next Undo. The steps stay on their own version; the head is not re-read
  until the last one is gone.
- Why only for ws.service.stale: under another writer's version every waiting edit is refused, whatever it holds. With any other
  refusal the refused step can be an earlier one, and the later ones are made on top of it; taking out only the last would leave
  a rest that is refused again. MG-4265's rule for that case (US1 scenario 3) stays as it is.
- Why not while something is kept already: the words on the screen then say "Undo takes them out", so Undo does that.
- Alternative considered: Undo takes kept edits out one at a time, always. Rejected for now: the words promise the way back to a
  song that saves again in one step (SC-006).
- Way 1 of the reader (the end of the Windows session) is a limit of this feature, owned by MG-4370. Way 5 (an arrived save) is
  repaired in MG-4265.

Planted faults, in C:/GIT/MidiGenesis-tmp/spec-handover/planted-4132-4265-2.patch, which carries P1 to P7, P13 to P15 and P17 to
P23 over to the changed code (it replaces planted-4132-4265.patch, which no longer applies), and:

| Plant | Fault | Must be caught by |
|-------|-------|-------------------|
| P24 | Undo as the first click runs the ordinary save, as before | firstUndoTakesOnlyTheLast; anotherWriterTakesEditsBack(undo) |
| P25 | takeBackLast takes all waiting edits out | core.workspace_autosave_standalone (checkUndoTakesOnlyTheLast); firstUndoTakesOnlyTheLast; anotherWriterTakesEditsBack(undo) |
| P26 | see MG-4265 research.md | |

Results: filled in from the log of the joint run.
