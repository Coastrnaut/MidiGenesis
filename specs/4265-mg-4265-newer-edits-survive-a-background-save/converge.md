# Analysis: MG-4265, before the joint build with MG-4132 (2026-12-23)

Lines of commit 7b9bff2475. "Green" means the log C:/GIT/MidiGenesis-tmp/slot6-4265-green.log of commit 1e33789bcc; the red run of the
same tests is slot6-4265-red.log. What changed after that commit is marked "not run yet". The table is filled in again after the joint
run (T014 to T018), and only then counts as the converge table.

| Id | AC | Code (file:line) | Test | State |
|----|----|------------------|------|-------|
| FR-001 the newer edits stay, in order | AC-1 | src/workspace/autosave.cpp:345 (newer edits kept) | refusedByLock, refusedAgain, changedElsewhere (tests/core_standalone/mg4265_newer_edits_check.cpp:105, :125, :144); newerEditSurvivesRefusal (tests/gui/test_studio_autosave.cpp:164) | red, then green |
| FR-001 the refused edit is named with the next one | AC-1 | autosave.cpp:349-354 (combinedLabel) | the same tests, names "first; second" | not run yet |
| FR-002 saved next by the timer, also after Undo waited | AC-1 | autosave.cpp:357-361 (armed again); src/gui/document.cpp flushPending, armSaveTimer before the early return | refusedByLock; newerEditSurvivesRefusal (Undo waits) | red, then green; the studio rows change in the merge |
| FR-003 changed elsewhere: held | AC-1, AC-4 | autosave.cpp:355-356 (report, no deadline, the version isn't read again) | changedElsewhere; newerEditSurvivesRefusal (changed elsewhere) | red, then green |
| FR-004 nothing to save: newer edits stay and are saved | AC-2 | autosave.cpp:345, :357-361 | nothingToSave (:168); newerEditSurvivesRefusal (nothing to save) | red, then green |
| FR-005 is it stored already? | AC-3 | autosave.cpp:155 arrivedSteps, :196 confirmArrived; used at :244 and :327 | arrived, arrivedPlanDetached, arrivedThenOther (:187, :203, :241) | red, then green |
| FR-006 stored edits aren't stored again | AC-3, AC-4 | autosave.cpp:196 confirmArrived removes them; flush :244 goes on with the rest | arrivedWithNewer, arrivedTwoSteps, arrivedTwice, arrivedThenOtherWithNewer (:219, :297, :313, :258) | red, then green |
| FR-007 never over a newer version | AC-4 | the store refuses a save on an older version; the held edits keep theirs (autosave.cpp:355) | changedElsewhere, arrivedThenOther, notArrived (:334) | green; notArrived is a guard and was green before too |
| FR-008 never "saved" with unsaved edits | AC-1 | autosave.cpp:357-361 markPending, :356 report | badgeHonest() at the end of the cases | green |
| FR-009 without a newer edit as today | AC-1 | autosave.cpp:366-375 | core.workspace_autosave_standalone, core.fault_autosave_uncertain_standalone, test_fault_edit_race | green (slot6-ctest-4265.log) |
| SC-001 0 newer edits gone | AC-1, AC-2 | as FR-001, FR-004 | all cases with a newer edit | green |
| SC-002 stored within 2 s as one version | AC-1, AC-2 | as FR-002 | newerEditSurvivesRefusal (versions + 1, by the timer) | green |
| SC-003 0 false "not saved", 0 second versions | AC-3, AC-4 | as FR-005, FR-006 | the arrived cases | green |
| SC-004 the other version stays current | AC-4 | as FR-007 | changedElsewhere; newerEditSurvivesRefusal (changed elsewhere) | green |
| SC-005 today's program fails | AC-1, AC-2, AC-3 | the code before the repair | slot6-4265-red.log: 14 of 15 cases | red as required |

By reading only: "the check itself can't read the song" (autosave.cpp:155 arrivedSteps returns "none stored" after each read error). No test
hook makes a single read fail.

Added on 2026-12-23 after reader Y: FR-006, edits left after a save that arrived stay kept: src/workspace/autosave.cpp confirmArrived,
test arrivedRestStaysKept, not built or run yet. Known limit in spec.md: the end of the Windows session (MG-4370).

Open on 2026-12-23: T015, T017 to T021. All closed since (see tasks.md and the last section).

## 2026-12-24, first look by the group-2 builder (the converge that counts is the lead's named reader, 5b)

Commit: the group-2 branch after 79590acdb1. Every row above marked "not run yet" was built and run: core.mg4265_newer_edits,
test_studio_autosave, core.workspace_autosave_standalone and core.fault_autosave_uncertain_standalone passed
(C:/GIT/MidiGenesis-tmp/group-logs/g2/test-3.log); the planted faults P1-P7 and P26 each turned their cases red (research.md R7).

Entry point: the studio window, any note edit in the piano roll while the background save runs (offscreen in
test_studio_autosave) -> src/gui/document.cpp:415 storePendingEdits, :267 flushPending, :252 flushKeeping, :323 settleStore,
:340 armSaveTimer -> src/workspace/autosave.cpp:256 flush, :342 finishAsync, :197 arrivedSteps, :238 confirmArrived.
Current lines (the table above names those of 7b9bff2475). Labels of every test named: tier_gate.

Acceptance (research template):

```
PATH   window: piano roll > two note edits within one autosave interval, while the first save is refused by the song folder
INPUT  edit A stored in the background and refused; edit B made meanwhile
SEES   the save status names the unsaved edits after the attempt (never "saved" while one is unsaved)
STORED edit B in the song's newest version after the next timer save; no second copy of an edit that arrived
KILL   covered as "a save that arrived but was reported failed" (arrived cases): nothing stored twice, the rest kept
NOT    planted P1/P2: B is thrown away (red); P26: the rest loses its kept mark (red)
TEST   test_studio_autosave newerEditSurvivesRefusal and messageNamesUnsavedOnly (gate tier, the window's document offscreen,
       not the menu or keyboard path); core.mg4265_newer_edits (gate tier, the library)
```

T014 was open here; it was done the same day (research.md R7).

## 2026-12-30, the table with today's lines (T024)

Commit read: b40115a3d4. By reading only, by an agent that built none of this feature. Function names are given, because the lines move.
Log for "green": gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log: core.mg4265_newer_edits, test_studio_autosave, core.workspace_autosave_standalone,
core.fault_autosave_uncertain_standalone and test_fault_edit_race Passed.

| Id | Code today | Test cases |
|----|------------|------------|
| FR-001 newer edits stay, in order | src/workspace/autosave.cpp:387-411 finishAsync: `pending_` is never cleared; the refused edits' names go to the first newer one (:395-400 combinedLabel); or :383-390, where all of them stay | refusedByLock, refusedAgain, changedElsewhere; newerEditSurvivesRefusal |
| FR-002 saved next by the timer | autosave.cpp:403-407 (settleFailure :404, markPending :405, armed_ :406); src/gui/document.cpp:305 and :384 armSaveTimer | refusedByLock; newerEditSurvivesRefusal (Undo waits) |
| FR-003 changed elsewhere: held | autosave.cpp:394 `held`, :401-402 report only | changedElsewhere; newerEditSurvivesRefusal (changed elsewhere) |
| FR-004 nothing to save | autosave.cpp:391 (`ws.bridge.noop`), :408 NoChange | nothingToSave; newerEditSurvivesRefusal (nothing to save) |
| FR-005 is it stored already? | autosave.cpp:197 arrivedSteps, :238 confirmArrived; asked at :288 (flush) and :373 (finishAsync) | arrived, arrivedPlanDetached, arrivedThenOther |
| FR-006 stored edits aren't stored again; the rest stays kept | autosave.cpp:247 erase, :250-252 restKept | arrivedWithNewer, arrivedTwoSteps, arrivedTwice, arrivedThenOtherWithNewer, arrivedRestStaysKept |
| FR-007 never over a newer version | autosave.cpp:248 (false, the bridge keeps its version), :394 | changedElsewhere, arrivedThenOther, notArrived |
| FR-008 never "saved" with unsaved edits | autosave.cpp:364-367, :377, :405 markPending | badgeHonest() in the cases |
| FR-009 without a newer edit as today | autosave.cpp:412 on. Kept edits (MG-4132): autosave.cpp:383-390 with keeps (:157): every edit stays when the caller asked for it or edits were kept before; set in src/gui/document.cpp:283, :868 and :1233 | the three neighbour tests above |
| SC-001 to SC-004 | as FR-001/004, FR-002, FR-005/006, FR-007 | as there |
| SC-005 today's program fails | the red run of 2026-12-23 (slot6-4265-red.log); not run again | 14 of 15 cases |

Still by reading only: a read error counts as "none stored" (autosave.cpp:200 and :212). No hook makes a single read fail. Nothing else is open.
The line numbers of finishAsync and the MG-4132 branch were corrected the same day after an outside read (closeout/reads-g22-c.md, second part).

At 25f1369be9 (2026-12-30) src/workspace/autosave.cpp is unchanged; in src/gui/document.cpp the lines moved by one: armSaveTimer :306 and :385, kept edits
:284, :869 and :1234. The five tests Passed again: gate MG-1807 run 20261230T185651Z, C:/GIT/MidiGenesis-tmp/evidence-backup-g29/test-product.log,
sha256 53407c28ef.
