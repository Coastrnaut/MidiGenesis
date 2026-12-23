# Specification Analysis Report: MG-4132 (before implement, 2026-12-22)

Read-only report of /speckit-analyze over spec.md, plan.md, tasks.md and the constitution, kept as the feature's record.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec FR-006; plan R4 | No command applies or undoes a kept candidate, so AC-5's command-line part is met only through the shared rule on `studio chart patch` | Keep as decided; report to the lead as an open point |
| U1 | Underspecification | MEDIUM | candidate_flow.cpp:272 (reload, FR-014 of MG-3590) | The stop between commit and confirmation marks a candidate applied when the head's note hash equals the result's; with MG-4133 a controller-only candidate has equal note hashes for base and result | Use the whole-song rule there too (T012); keep the "[candidate id]" reason check |
| I1 | Inconsistency | LOW | tasks T013 | Whether the new GUI test needs a dropped-tests row is unknown until configure | Decide at T013 from the governance check |

No duplication, no vague terms, no constitution conflict (mg_core stays Qt-free; Apply untouched).

## FR / SC / AC table (where each is changed today, and its test)

| Item | Ledger AC | Code today (file:line) | Test (task) |
|------|-----------|------------------------|-------------|
| FR-001 | AC-1 | src/generators/candidate_record.cpp:164-172 (undo, note hash) | candidate_record_check.cpp (T004), test_candidate_every_change_gui.cpp (T005) |
| FR-002 | AC-1 | src/generators/candidate_record.cpp:169 (one fixed message) | T004, T005 |
| FR-003 | AC-2 | src/orchestration/candidates/candidate_flow.cpp:478-520 (undo commit, unchanged) | T005 |
| FR-004 | AC-3 | src/generators/candidate_record.cpp:115-134 (check, note hash at :131) | T007, T008 |
| FR-005 | AC-4 | candidate_record.cpp:49-60 (recordText), :187-200 (restore); candidate_flow.cpp:93-126, 128-180 (JSON) | T010, T011 |
| FR-006 | AC-5 | src/gui/candidate_flow_panel.cpp:180-193 (undoSelected, report) | T005, T008; chart patch cli (MG-4133 T005) |
| SC-001 | AC-1 | as FR-001 | T005 (5 of 5) |
| SC-002 | AC-2 | as FR-003 | T005 |
| SC-003 | AC-1 | planted P1 | T016 |
| SC-004 | AC-4 | as FR-005 | T010, T011, planted P4 |

Coverage: 6/6 FR and 4/4 SC have tasks; 17 tasks; 0 critical issues.

## Next actions

No critical issue: proceed to implement; fold U1 into T012.

## After implement (2026-12-22): where each FR, SC and AC is met

| Id | AC | Code (file:line) | Test (file:line, CTest name) |
|----|----|------------------|------------------------------|
| FR-001 | AC-1 | src/generators/candidate_record.cpp:292 (Undo refused when songChanges(result, current) is not empty), :88 songChanges | tests/gui/test_candidate_every_change_gui.cpp:101 (test_candidate_every_change_gui: tempo, controller, articulation, section, lock); tests/core_standalone/candidate_record_check.cpp:307 (core.candidate_records, 16 kinds); tests/core/test_candidate_flow.cpp:280 (core.candidate_flow: head and state unchanged) |
| FR-002 | AC-1 | src/generators/candidate_record.cpp:88 (fixed order), :139 (chart text named only when nothing else differs) | candidate_record_check.cpp:273 wholeSong (each kind alone, two kinds, chart text) |
| FR-003 | AC-2 | src/generators/candidate_record.cpp:292 (no later change: base returned as today) | test_candidate_every_change_gui.cpp:133; candidate_record_check.cpp:307 (id counter moved: still undone) |
| FR-004 | AC-3 | src/generators/candidate_record.cpp:251 (check and reserve compare songChanges(base, current)) | test_candidate_every_change_gui.cpp:152 applyUsesTheSameRule; candidate_record_check.cpp:344 applySameRule |
| FR-005 | AC-4 | src/generators/candidate_record.cpp:171 (result-content written only when set), :187 (set only beyond notes), :239 and :313 (altered checks); src/orchestration/candidates/candidate_flow.cpp:110, :153-155 (optional JSON field) | candidate_record_check.cpp:369 recordsKeptBefore (literal record text of today's format, id = its SHA-256, restores); test_candidate_flow.cpp:280 (notes-only JSON has no resultContent, same id after reopen) |
| FR-006 | AC-5 | src/gui/candidate_flow_panel.cpp:194 ("Refused (<code>): <message>", unchanged display) | test_candidate_every_change_gui.cpp:101; command line: tests/mgl/chart_patch_check.cpp:1014 (cli.studio.chart_patch keeps under the shared rule) |
| SC-001 | AC-1 | as FR-001 | test_candidate_every_change_gui.cpp:101 (5 of 5) |
| SC-002 | AC-2 | as FR-003 | test_candidate_every_change_gui.cpp:133 |
| SC-003 | AC-1, AC-3, AC-4 | planted P1, P2, P4 (research.md R5, R6) | P1: core.candidate_records:321, core.candidate_flow:301, GUI tempo case; P2: applyUsesTheSameRule; P4: candidate_record_check.cpp:386 |
| SC-004 | AC-4 | as FR-005 | candidate_record_check.cpp:369 |
| FR-001 (plan, intent constraints; reader 2026-12-22) | AC-1 | src/orchestration/candidates/candidate_flow.cpp:496-508 (the head against what Apply wrote: plan state, detach reason, plan hash, constraints), refused with the kinds at :511-525 | tests/core/test_candidate_flow.cpp:290 beyondTheScore (constraints refused and kept; with a tempo change both named; both taken back: Undo works); tests/gui/test_candidate_every_change_gui.cpp:304 undoSeesConstraints |
| FR-002 (plan, intent constraints) | AC-1 | candidate_flow.cpp:515 (score kinds first, then plan, intent constraints) | test_candidate_flow.cpp:290 "(tempo or metre, intent constraints)" |
| FR-007 | AC-1, AC-3 | src/gui/candidate_flow_panel.cpp:165 editsStored, :174 (Apply), :196 (Undo); Discard writes no song (:184); src/gui/studio_shell.cpp:1341 (stores via revisionToken, compares displayToken and committedRevisionToken, as the compare dock :1490) | tests/gui/test_candidate_every_change_gui.cpp:210 editJustBeforeTheClickIsKept (studio window, 2 s pause: Undo, Apply, Discard); :276 notRunWhenEditsCannotBeStored |
| SC-005 | AC-1 | as FR-007 | test_candidate_every_change_gui.cpp:210 (1 of 1 for Undo and for Apply) |
| Edge: Undo after a change that was taken back | AC-2 | candidate_record.cpp:292 (compares the current song, not the history); candidate_flow.cpp:496 (compares content, the detach reason is kept once detached) | test_candidate_flow.cpp:290 (tempo and constraints taken back, then Undo works) |

Gaps and open points: AC-5's command-line part has no Apply or Undo command to test (no such command exists, MG-3590);
the command line meets the shared rule where it keeps candidates (`studio chart patch`). The lead decides whether a
command is wanted (a new id). AC-4 is tested in the store and through the saved project (CandidateFlow::open), not in
the studio window. Final run 47 of 47 (MidiGenesis-tmp/slot6-4133-converge.log, same build).
| FR-001 (plan text, with MG-4053) | AC-1, AC-2 | src/orchestration/candidates/candidate_flow.cpp undo: the song compared without "mgl.plan"; a present text that is neither the candidate's nor what Apply writes is named "plan" | tests/core/test_candidate_flow.cpp planText (Undo at once with the text removed, after a note edit "(notes)", after a plan edit "(plan)", older build with the text kept); trial merge with fix/recheck-studio-2 (see the report) |
| FR-007 (every way) | AC-1, AC-3 | src/gui/studio_shell.cpp StudioShell::storePendingEdits, wired to the kept candidates, AI verbs, approvals and compare dock; src/gui/ai_verb_panel.cpp applyResult; src/gui/approval_inbox_panel.cpp decide (not Reject) | tests/gui/test_ai_verbs_gui.cpp applyStoresPendingEditsFirst (studio window), applyNotRunWhenEditsCannotBeStored; tests/gui/test_approval_inbox_panel.cpp approvalStoresPendingEditsFirst |
| SC-003 (planted, reader's findings) | AC-1 | research.md R7: P6, P7, P8, P9 | each caught (slot6-plantC.log, slot6-plantD.log) |

## New analysis of 2026-12-23 (after reader round q; replaces the two FR-007 rows and the SC-005 row above)

Report of /speckit-analyze over spec.md, plan.md, tasks.md and the constitution, before the joint build with MG-4265.

| ID | Category | Severity | Location(s) | Summary | Outcome |
|----|----------|----------|-------------|---------|---------|
| I1 | Inconsistency | MEDIUM | plan.md Summary, contract, T002 | They gave ten change words, FR-002 twelve | Corrected: ten of the song, and "plan" and "intent constraints" beside it |
| U1 | Underspecification | MEDIUM | plan.md Source Code | The saving part of FR-007 (autosave, document, the buttons) wasn't in the plan | Added |
| C1 | Coverage | HIGH | FR-007, before today's change | An edit whose save FAILED was not protected against a later refusal | FR-007 now says "refused or failed"; SC-007; T029, T030 |
| C2 | Coverage | MEDIUM | FR-007 | Selection proposals, Develop idea and the composer's Approve had no test with a refused save | T031, T032; importing with the merge, T033 |

Coverage: 7 of 7 FR and 7 of 7 SC have tasks; 35 tasks; no constitution conflict; 0 critical.

Lines of commit 7b9bff2475. "Not run yet" means: written, but built and run only with the joint build (T035).

| Id | AC | Code (file:line) | Test, and its log in C:/GIT/MidiGenesis-tmp |
|----|----|------------------|------|
| FR-007, saved before the button writes | AC-1, AC-3 | src/gui/document.cpp:358 storePendingEdits, :202 flushKeeping; handed to the buttons at src/gui/studio_shell.cpp:1256 (Approvals), :1278 (AI verbs, and the brief editor by src/gui/ai_verb_panel.cpp:603), :1356 (kept candidates), :1397 (Promote), :1517 (compare dock); src/gui/mainwindow.cpp:2762 (Accept part); src/gui/panels.cpp:262 (variants) | editJustBeforeTheClickIsKept, notRunWhenEditsCannotBeStored, refusedSaveStopsApply; applyStoresPendingEditsFirst (AI verbs, brief editor); approval, promote and acceptPart ...StoresPendingEditFirst: slot6-trial-run.log 60 of 60 |
| FR-007, a refused edit stays | AC-1 | src/workspace/autosave.cpp:255 (this thread), :337 (writer thread) | test_refused_edit_stays whateverThePersonClicks: red in slot6-bins/red4132, green in slot6-bins/tip4132 (23 of 23) |
| FR-007, an edit whose save failed stays | AC-1 | src/workspace/autosave.cpp:127 report (kept in both cases) | checkFailedThenRefused (workspace_autosave_check.cpp:627), failedSaveThenRefusedByTheTimer (test_refused_edit_stays.cpp:491): not run yet |
| FR-007, the words and the ways out | AC-1 | src/gui/document.cpp:193 notSavedWords | every row above; namesAnEditOnItsWay (:525) |
| FR-007, Undo takes refused edits out, never failed ones | AC-1 | src/gui/document.cpp:532 undo | undoTakesItOut (:370) green in tip4132; the failed case: not run yet |
| FR-007, proposals | AC-1 | src/gui/mainwindow.cpp:2471, src/gui/develop_idea_panel.cpp:252 | two rows of whateverThePersonClicks, proposalIsAcceptedAfterwards (:472): not run yet |
| FR-007, Approve in the composer | AC-1 | src/gui/document.cpp:480 approve (its own save attempt) | approveStopsWhenAnEditIsRefused (test_composer_session.cpp:107), approveTriesTheSaveItself (test_refused_edit_stays.cpp:456): not run yet |
| FR-007, another song | AC-1 | storeSong, only in the merge (T033) | row "Import another song", in the merge: not run yet |
| SC-005 | AC-1 | as FR-007 | editJustBeforeTheClickIsKept: slot6-trial-run.log |
| SC-006 | AC-1 | as FR-007 | 15 ways and Undo in slot6-bins/tip4132; four ways added since: not run yet |
| SC-007 | AC-1 | src/workspace/autosave.cpp:127 | checkFailedThenRefused (4 rows) and once in the window: not run yet |

Open: AC-5 has no Apply or Undo on the command line; that needs a note in the ledger, which the lead writes.

## Addition of 2026-12-23 (after reader Y; by symbol, since the lines above belong to 7b9bff2475)

| Id | AC | Code | Test |
|----|----|------|------|
| FR-007, Undo as the first click; SC-008 | AC-1 | src/workspace/autosave.cpp keeps, takeBackLast; src/gui/document.cpp stepHistory, takeBackLastEdit | checkUndoTakesOnlyTheLast, firstUndoTakesOnlyTheLast, anotherWriterTakesEditsBack(undo): not built or run yet |
| FR-007, proposals | AC-1 | as above | proposalIsAcceptedAfterwards had been dropped in the merge and is back, with an edit that only the folder refuses: not built or run yet |

Known limits, named in spec.md: the end of the Windows session and a crash (MG-4370 covers logging off and shutting down), and a
song opened with File > Open on a full disk (MG-4349). Coverage: 7 of 7 FR and 8 of 8 SC have tasks; 41 tasks.
