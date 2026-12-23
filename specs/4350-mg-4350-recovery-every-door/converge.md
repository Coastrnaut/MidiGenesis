# Converge: MG-4350 (the recovery question and the after-open steps from every door)

Assessed at feat/mg-4350-recovery-every-door fe50004efb (code as at 64f02e17dc; fe50004efb corrects the test and the
spec after the red run). Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/4350/ (red run on 2379b18f51: red.log; first tip
run: targeted.log) and run2/ (final test: mg4350.log, plant-<switch>.log, plants.txt, grep.log).

## Red run (T003, 2379b18f51 = the test on today's code)

ac01 (start with --workspace) passed: the control. ac02 (recent song) failed: "the recovery question was not asked for a
song opened from the start screen". ac05 (draft-branch close) failed: "a normal close on a draft branch was reported as a
session that did not close normally". Two cases of that first test were wrong and were corrected in fe50004efb:
ac03 failed for a reason the test did not intend ("a workspace is already attached"): a second song in a window that
shows one is refused before any scan, so it is not a door today (spec Clarification 2 and Edge Cases amended; ac03 now
checks the refusal: nothing opened, nothing written, no question). ac04 passed on today's code because it checked only
that a backup status exists (the scheduler is made at attach, document.cpp:1272-1280); it now waits for the first backup
made at open. The red run was not repeated on today's code for the new ac04; the SIGNAL plant (no after-open steps for
an attach outside openSongWorkspace, which is today's behaviour) stands for it and fails ac04.

## Table

| Item | Met by (code / test) | Evidence | Result |
|---|---|---|---|
| FR-001 one place, every door | src/gui/mainwindow.cpp:148 (installRecoveryQuestion whenever the question is on), :1561; src/gui/document.cpp:828 (workspaceAttached after every successful attach); mainwindow.cpp:151 (connect), :1636 | ac01, ac02, ac04 | pass (run2 6 of 6) |
| FR-002 the MG-346 question, once per open, before anything is written | the decider in attachImpl, unchanged (document.cpp ~1205-1230) | ac02 asked == 1, song file unchanged | pass |
| FR-003 Open read-only, Escape: read-only, nothing written, asked again | mainwindow.cpp:1574 (Escape = read-only), document.cpp:1225 (read-only reopen, nothing written) | ac02: read-only, then Escape in a new window, asked again, file byte-identical twice | pass |
| FR-004 after-open steps once after every attach | mainwindow.cpp:1643-1665 afterSongAttached; :1636 openSongWorkspace; :151 the signal for the New Song ways | ac04: the first backup is made for a New Song attach | pass |
| FR-005 open on the branch the window last showed; outside checkpoints never decide | document.cpp:1062 shownBranch, :1074 rememberShownBranch, :1116 (switchBranch), :1182 (attachImpl) | ac05 (no question after a draft-branch close), ac06 (newer outside checkpoint, opens on main) | pass |
| FR-006 plan text of that branch; status names it and the way back | afterSongAttached restores mgl.source; mainwindow.cpp:1657-1661 | ac05: plan text "on the draft", activeBranch Draft, status contains "Draft" and "back to main" | pass |
| FR-007 order with MG-4349 | agreed with a45ab8de59e4ba1fb: its question at the top of attachWorkspace, the busy guard, attachImpl, its journal clear, then this emit | by reading (MG-4349's own tests) | open here, by reading |
| FR-008 the person's way, one plant per part | the window offscreen with the question on; plants in C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plant-4350.patch | run2/plants.txt | pass |
| SC-001 2 of 2 doors ask once | ac01, ac02 | mg4350.log | pass |
| SC-002 nothing written after read-only and Escape; asked again | ac02 | mg4350.log | pass |
| SC-003 New Song ways get the steps | ac04 (the same attachWorkspace call as quick_start_wizard.cpp:306 and ai_new_song_window.cpp:115) | mg4350.log; the two windows themselves by reading | pass (one call tested) |
| SC-004 draft-branch close; outside checkpoint stays main | ac05, ac06 | mg4350.log | pass |
| SC-005 each plant breaks its part | QUESTION fails only ac02; SIGNAL only ac04; BRANCH only ac05; NEWEST only ac06 | run2/plants.txt, plant logs | pass |
| Edge: a second song in a window that shows one | refused doc.ws.attached before any scan (attachImpl) | ac03 | pass (out of scope as a door; MG-4349) |
| Edge: lock held, damaged song, Export cancelled, busy | unchanged paths (MG-325, MG-4049) | backlog.mg4049.ac01-ac10, test_studio_recovery in targeted.log | pass |
| Neighbours | test_studio_recovery, test_studio_backup, test_studio_branch_switch, test_start_screen, test_quick_start_wizard, test_document_workspace, test_open_progress, test_recovery_*, 25 test_workspace_*, mg4049 ac01-ac10 | targeted.log: 40 of 40 (the 2 failures there were the old ac02/ac03 test cases, corrected) | pass |
| Restore | build after removing the plants rc=0; `git grep MG_PLANT_ -- src include` rc=1 | run2/build-restore.log, grep.log | pass |

Not doors today, never counted as passing: File > Open, dropping a folder, a double click, a second window in one
program, a second song in a window that shows one. No AI new song window test exists in the targeted set by name; that
window's attach call is the one ac04 makes (by reading).

Converged; FR-007 stays by reading until MG-4349's lines are merged beside these.
