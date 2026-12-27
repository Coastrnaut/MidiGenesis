# Research: MG-4265

Read at 9ec7005af9 (fix/mg-4132-4133-candidates).

## R1 What today's code does

| Case | Code | Today |
|---|---|---|
| Refused, newer edit | autosave.cpp, `finishAsync`, branch "noop or isRefusal": `pending_.clear()` | newer edit gone, the message is about the older one |
| Nothing to save, newer edit | the same branch, outcome `NoChange`, no error | newer edit gone, no message |
| Arrived, reported as failed, retried in the background | `finishAsync` has no check for `ws.service.stale` | "changed elsewhere, not stored"; everything unsaved is gone |
| The same with a newer edit, retried on the window's thread | `flush` compares the current version only with the newest unsaved edit | the same false message; the newer edit is gone |

Whether each is real is shown by the red run (R7).

## R2 Newer edits after a refusal

- Decision: they stay unsaved. The refused edit isn't kept as a step of its own.
- Rationale: each step holds the whole song, so what is left of the refused change is in the next step. Keeping the refused
  step in the list would block every later save, because the steps are stored all or none.
- Alternatives: taking the refused change out of the newer edit needs a merge (MG-4259); keeping all steps, as before an
  action (MG-4132), leaves the person stuck during normal work.

## R3 When they're saved next

- Decision: timer on after a refusal by the edit itself (lock, text, and so on) and after "nothing to save"; timer off after
  "changed elsewhere".
- Rationale: after "changed elsewhere" the next try is refused for certain. Held edits count as kept (MG-4132), so a later
  save, for example by the timer after one more edit, doesn't take them back.
  The base version of the window isn't read again, so no later save can write the old song over the new one.
- Alternatives: reading the new version and saving on top of it overwrites the other change (forbidden by AC-4).

## R4 Recognising a save that arrived

- Decision: two checks, both only after `ws.service.stale`. (a) MG-563 as it is: the current version holds the music of the
  newest edit. (b) New: the versions that directly follow the edit's base have the content hashes that the save would have
  written, compared step by step.
- Rationale: a save is accepted only when its base is the current version, so an own save that arrived is always the first
  thing after the base. The full content hash also covers the plan and locks, and no song has to be loaded. MG-2447 uses
  the same hash for one version.
- When (b) finds only the first steps, the rest is saved on top if nothing else follows; otherwise it's held.
- The window takes over exactly the version that was compared (`adoptHead`), not a second read. A version stored in between
  is then found by the next save as "changed elsewhere".
- Alternatives: remembering the version token of the failed save: the failure answer carries none; comparing music only:
  misses a song whose plan was detached by the edit, and a version with something stored on top.

## R5 Order of the checks before an action (MG-4132)

- Decision: the arrived check runs first, then the MG-4132 rule for what is left. FR-009 stays.
- The message of `storePendingEdits` named the edits before the save ran. It now names what is unsaved afterwards, so an
  edit that arrived isn't listed.

## R6 Timer after a stopped action

`StudioDocument::flushPending` stops the save timer and returns early when the running save was refused. Before, nothing was
left to save then. Now a newer edit can be left, so the timer is set again.

## R7 Results

Built and run on 2026-12-23 in the build folder of slot 6; the logs are in C:/GIT/MidiGenesis-tmp.

| Run | Commit | Result | Log |
|---|---|---|---|
| New tests on the old code | 68ff563f75 with the tests of today | core.mg4265_newer_edits: 14 of 15 cases fail; notArrived passes, as a guard. core.workspace_autosave_standalone fails. test_studio_autosave: 9 pass, 5 fail (all four rows of newerEditSurvivesRefusal, messageNamesUnsavedOnly) | slot6-4265-red.log |
| The same with the repair | 1e33789bcc | both core tests pass, test_studio_autosave 14 of 14, test_refused_edit_stays 23 of 23 | slot6-4265-green.log |
| Wider tests | 1e33789bcc | 332 of 337 pass | slot6-ctest-4265.log |

In the red run test_refused_edit_stays also has 1 failure (namesAnEditOnItsWay). That is not this fault: the run had an older
version of that test.

The five failures of the wider run:

- test_document_workspace (refusedSongIsNotAnnounced): it still expected MG-1562's old way at that commit. The batch replaces the
  case (MG-3935); the merge takes the batch's version.
- test_ai_verbs_gui (storeThatCannotBeOpened): MG-4186, new on main, sets a damaged kept record aside, so the store that the test
  damaged opens again. The program is right; the test is written anew in the merge.
- cli.r6_journeys: the expected values changed on main (MG-4159, MG-4120), and midigenesis_mcp.exe in that folder is of
  2026-12-22. Inferred from the dates, not proven; it must pass in the joint run with a new build of that program.
- workspace.switch_journey and backlog.cap_0290.ac01: mg_qt_tests and the evidence cells weren't built.

After these runs one more fault was found by reading and repaired, not run yet: an edit made on top of a refused one didn't carry
the refused edit's name, so no message and no history entry named it (T017).

Planted faults (T015): filled in from the log of the joint run. Expected:

| Plant | Fault | Must be caught by |
|---|---|---|
| P1 | a refusal clears the newer edits | refusedByLock, changedElsewhere; newerEditSurvivesRefusal |
| P2 | "nothing to save" clears them | nothingToSave; newerEditSurvivesRefusal (nothing to save) |
| P3 | no stored check in `finishAsync` | arrived, arrivedWithNewer (background) |
| P4 | only the current version is compared | arrivedThenOther, arrivedWithNewer (this thread); messageNamesUnsavedOnly |
| P5 | the window reads the new version under held edits and the timer goes on | changedElsewhere; newerEditSurvivesRefusal (changed elsewhere) |
| P6 | the timer isn't set again after a stopped action | newerEditSurvivesRefusal (Undo waits) |
| P7 | the message names the edits before the attempt | messageNamesUnsavedOnly; namesAnEditOnItsWay (MG-4132's P16, the same fault) |
| P26 | edits left after a save that arrived are no longer kept (the code before today's repair) | arrivedRestStaysKept |

P26 was found by reader Y on 2026-12-23 (way 5): `confirmArrived` cleared the mark for all edits, also for those that weren't stored
yet. The patch for all faults is now planted-4132-4265-2.patch.

Planted faults, run on 2026-12-24 (group 2, slot-2b at the group branch). planted-4132-4265-2.patch no longer applies to
src/gui (MG-4132's parts moved), so the 4265 faults were taken into C:/GIT/MidiGenesis-tmp/spec-handover/planted-4265-g2.patch
(the same autosave.cpp hunks, P6 and P7 in document.cpp written again at today's lines); one build, one run per MG_PLANT value,
regex `mg4265|workspace_autosave|fault_autosave|studio_autosave`; logs in spec-handover/MG-4265-plants-run-2026-12-24/.

| Plant | Red (case or slot) | As expected |
|---|---|---|
| P1 | refusedByLock, refusedAgain, changedElsewhere; newerEditSurvivesRefusal (refused by the folder; Undo waits; changed elsewhere); core.workspace_autosave_standalone | yes |
| P2 | nothingToSave; newerEditSurvivesRefusal (nothing to save); core.workspace_autosave_standalone | yes |
| P3 | arrived, arrivedPlanDetached, arrivedTwoSteps, arrivedThenOtherWithNewer, arrivedRestStaysKept | yes |
| P4 | arrivedTwice, arrivedTwoSteps, arrivedThenOtherWithNewer, arrivedNamesOnlyUnsaved, arrivedRestStaysKept; messageNamesUnsavedOnly | yes |
| P5 | changedElsewhere; newerEditSurvivesRefusal (changed elsewhere); core.workspace_autosave_standalone | yes |
| P6 | newerEditSurvivesRefusal (refused by the folder, Undo waits) | yes |
| P7 | messageNamesUnsavedOnly | yes |
| P26 | arrivedRestStaysKept | yes |

The clean code passes the same regex (C:/GIT/MidiGenesis-tmp/group-logs/g2/test-3.log); the slot was clean after each run.

T014 run (2026-12-24, group 2, slot-2b at 9f94360627, main d253c9639f merged): `ctest --preset agent-ninja-product`
4648 of 4659 passed (C:/GIT/MidiGenesis-tmp/group-logs/g2/test-product.log); the 348 tests matching the touched-folder
regex all passed. The 11 others are outside this feature: programs this slot didn't build (7, and governance.r6_test_honesty
for the same reason), governance.interface_index (stale on main), governance.r7_skills_executables and
backlog.cap_0272.ac03 (python and mg_evidence_poll not started in this slot).
