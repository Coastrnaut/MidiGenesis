# Tasks: An edit made while a background save runs is never thrown away (MG-4265)

**Input**: specs/4265-mg-4265-newer-edits-survive-a-background-save/ (spec, plan, research, data-model, contracts)
**Tests**: requested: one per case, first red on today's code; planted faults as patches outside the repository
(C:/GIT/MidiGenesis-tmp/spec-handover/planted-4132-4265-2.patch, one patch for MG-4132 and MG-4265; the environment variable
MG_PLANT, which exists only in the patch, chooses the fault), never as a switch in the product.

## Phase 1: Setup

- [X] T001 Register the new core test `core.mg4265_newer_edits` (tests/core_standalone/mg4265_newer_edits_check.cpp, linked with mg_core, passes on "mg4265_newer_edits_check: OK") in tests/workspace_saving.cmake; every case is a function of its own, all run, and each prints its name with ok or FAILED

## Phase 2: Foundational

No shared groundwork: the feature changes existing functions.

## Phase 3: User Story 1 - The next edit survives a refused save (P1)

**Goal**: newer edits stay after a refusal; saved next, or held when the song was changed elsewhere.
**Independent test**: cases refusedByLock and changedElsewhere; the studio document with its writer thread.

- [X] T002 [US1] Case refusedByLock in tests/core_standalone/mg4265_newer_edits_check.cpp: the edit in flight changes a locked note, the newer one puts it back and moves another note; after the refusal the newer edit is shown, pending and has a deadline, the badge isn't "saved"; the next store writes exactly one version with it (FR-001, FR-002, SC-002)
- [X] T003 [US1] Case refusedAgain in the same file: the newer edit leaves the locked note changed; it's still pending after the first refusal; its own store is refused, it's taken back with the error, the stored song is unchanged (Edge Cases)
- [X] T004 [US1] Case changedElsewhere in the same file: two newer edits; after the refusal both are pending in order without a deadline, the badge is failed, the bridge still names the old version, the other version is current; a store forced afterwards is refused and the other version is still current (FR-003, FR-007, SC-004)
- [X] T005 [P] [US1] tests/gui/test_studio_autosave.cpp, newerEditSurvivesRefusal: a real workspace and writer thread; the newer edit is made while the store runs; row "refused by the folder" (first written with a lock, T018): saved by the timer without another step; row "changed elsewhere": still shown, the other version current; row "refused by the folder, Undo waits": Undo is pressed while the store runs, only the refused edit goes, the newer edit is still shown and saved by the timer (US1 scenario 3)
- [X] T006 [US1] src/workspace/autosave.cpp `finishAsync`: a refusal keeps the newer edits (contract rule 3); the rule in words in include/midigenesis/workspace/autosave.h; tests/core_standalone/workspace_autosave_check.cpp: the case that asserted the loss ("drag 4") now expects it held
- [X] T007 [US1] src/gui/document.cpp `flushPending`: set the save timer again before the early return after a refused running save (research R6)

## Phase 4: User Story 2 - The next edit survives a save that had nothing to save (P1)

**Independent test**: case nothingToSave.

- [X] T008 [US2] Case nothingToSave in tests/core_standalone/mg4265_newer_edits_check.cpp, and the same with the writer thread in tests/gui/test_studio_autosave.cpp (newerEditSurvivesRefusal, row "nothing to save"): the newer edit is pending with a deadline, the badge is pending, the next store writes one version with it (FR-004, SC-002)
- [X] T009 [US2] src/workspace/autosave.cpp `finishAsync`: "nothing to save" keeps the newer edits (contract rule 2)

## Phase 5: User Story 3 - A save that arrived is said to be saved (P2)

**Independent test**: the arrived cases, with the store's test hook that writes and then reports an error.

- [X] T010 [US3] Cases in tests/core_standalone/mg4265_newer_edits_check.cpp: arrived (background retry: confirmed, no second version), arrivedWithNewer (the newer edit is stored once, on top), arrivedThenOther (something stored on top: confirmed, nothing written, the other version shown), arrivedThenOtherWithNewer (the newer edit held, the arrived one no longer in the list), arrivedTwoSteps (both edits of one save count), arrivedTwice (two saves in a row arrive and are reported as failed), arrivedPlanDetached (a song whose attached plan the edit detached), and arrivedWithNewer and arrivedThenOther once more through retry on this thread; notArrived (someone else's version directly after the base is never taken for an own save) (FR-005, FR-006, FR-007, SC-003)
- [X] T011 [US3] src/workspace/autosave.cpp: the private helpers `arrivedSteps` and `confirmArrived`, used by `flush` and `finishAsync` (contract "Stored already"; research R4)
- [X] T012 [US3] src/gui/document.cpp `storePendingEdits`: name the edits that are unsaved after the attempt; case in tests/gui/test_studio_autosave.cpp (messageNamesUnsavedOnly) (research R5)

## Phase 6: Polish and proof

- [X] T013 Red run: the new tests on today's code, before T006, T007, T009, T011, T012; log C:/GIT/MidiGenesis-tmp/slot6-4265-red.log; result per case in research.md R7. A case that isn't red is named there as not real, or as a guard
- [X] T014 (2026-12-24, group 2: counts in research.md R7, test-product.log) Merge main, configure, build mg_core_tests and mg_studio_tests, run the feature's tests and those of the touched folders (`mg4265|workspace_|fault_|disk|autosave|document|studio_|candidate|ai_verb|approval|journey`) and `agent-ninja-product`; log and counts in research.md R7
- [X] T015 (2026-12-24, group 2: P1-P7 each red as expected, table in research.md R7; the patch is now planted-4265-g2.patch, see there) Planted faults, all in the one patch, one chosen by MG_PLANT for each run: P1 refusal clears the newer edits, P2 "nothing to save" clears them, P3 no stored check in `finishAsync`, P4 only the current version is compared, P5 the window reads the new version under held edits and the timer goes on, P6 the timer isn't set again after a stopped action, P7 the message names the edits before the attempt; each makes its tests fail, then the clean code passes; table in research.md
- [X] T016 (2026-12-24, group 2: first look added to converge.md; the read-failure case stays "by reading" there) converge.md: each FR, SC and AC with file:line and test; "the check can't read the song" is shown there by reading (no hook makes a single read fail)
- [X] T017 (2026-12-24, group 2: core.mg4265_newer_edits and test_studio_autosave passed with the names expected, group-logs/g2/test-3.log) The refused edit's name goes to the edit made on top of it (src/workspace/autosave.cpp `finishAsync`; FR-001); expected in refusedByLock, changedElsewhere, checkAsyncStore and newerEditSurvivesRefusal; to be run with the joint build
- [X] T018 (2026-12-24, group 2: MG-3931 and MG-3934 are on main; the lock rows of newerEditSurvivesRefusal use a song only the folder refuses, tests/gui/test_studio_autosave.cpp:160; passed, test-3.log) In the merge with integ/round3-small: MG-3931 refuses an edit of locked music where it is made, so the two lock rows of newerEditSurvivesRefusal use a song that only the folder refuses; `takenBack` (MG-3934) stays empty while the refused edit is part of a newer one, and "nothing to save" stays "no change"; C:/GIT/MidiGenesis-tmp/rechecks/merge-4132-4265.md

## Phase 7: Reader Y's findings of 2026-12-23 (read-y-edits.md, not built yet)

- [X] T019 (2026-12-24, group 2: passed, test-3.log; red under P3, P4 and P26) [US3] Case arrivedRestStaysKept in tests/core_standalone/mg4265_newer_edits_check.cpp: a save arrives and is reported as failed, a newer edit was made meanwhile; the first counts as stored and the newer one is still kept; another writer stores a version; the timer's save is refused and the newer edit is still pending, shown and named (Edge Cases, FR-006, SC-001)
- [X] T020 (2026-12-24, group 2: built and run with T019) [US3] src/workspace/autosave.cpp `confirmArrived`: edits that are left keep the mark that they were kept (FR-006)
- [X] T021 (2026-12-24, group 2: run from planted-4265-g2.patch, the same autosave.cpp hunk; arrivedRestStaysKept red, nothing else; research.md R7) Planted fault P26 (the mark is lost) in C:/GIT/MidiGenesis-tmp/spec-handover/planted-4132-4265-2.patch; the run of T015 uses it, too; it makes arrivedRestStaysKept fail; recorded in research.md R7
- [X] T022 (2026-12-24, by reading: docs/guides/professional.md:166-167) docs/guides/professional.md, "Versions and branches": an edit made while a save runs stays (one text with MG-4132 T040)

## Dependencies

T001 -> T002..T005, T008, T010 -> T013 -> T006, T007, T009, T011, T012 -> T014 -> T017 -> T018 -> T019 -> T020 -> T021 -> T015 -> T016. T022 is a
text and waits for nothing.

## Parallel examples

T005 (GUI file) runs beside T002 to T004 (core file).

## Implementation strategy

All tests first, one red run, then the three fixes in one change of `finishAsync`, since they share its branches.

Note (2026-12-23, group 2): read against the code copy at 50da34ec22: T017 (src/workspace/autosave.cpp finishAsync, the
combinedLabel of the refused steps and the first newer one), T019 (tests/core_standalone/mg4265_newer_edits_check.cpp
arrivedRestStaysKept), T020 (confirmArrived keeps `kept_` for what is left), T021 (P26 in planted-4132-4265-2.patch) and T022
(docs/guides/professional.md:166) are written. T014-T021 boxes stay open until the joint build and its run (T014, T015 with
MG_PLANT), then converge.md is renewed with the 5b table (T016).

## Phase 8: Convergence

- [x] T023 Read the stored version's history entry after the timer save in `refusedByLock` and require the name "first; second" (tests/core_standalone/mg4265_newer_edits_check.cpp), red with planted-4265-refused-name-lost.patch per FR-001 (partial) (ticked 2026-12-26 from the logs: green, "Test #4881: core.mg4265_newer_edits ... Passed", gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; red with planted-4265-refused-name-lost.patch, integration check join-r2/g8b at c2fe184ad3, 2026-12-26, p32-4265-name.log: "Test #4881: core.mg4265_newer_edits ...***Failed  Required regular expression not found. Regex=[mg4265_newer_edits_check: OK"; green again after the plants: p32-clean "100% tests passed out of 6")
- [x] T024 (2026-12-30; independent reader: met with his corrections, "no new read is needed", C:/GIT/MidiGenesis-tmp/closeout/reads-g22-c.md, second part, sha256 e1ab6dd818, read at 7d63e7d777; all of them are in converge.md; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt: converge.md, last section, read at b40115a3d4) Renew the table of converge.md with today's lines (finishAsync, arrivedSteps, confirmArrived in src/workspace/autosave.cpp) and take out the "Open" lines that are closed per plan: converge record (contradicts)
