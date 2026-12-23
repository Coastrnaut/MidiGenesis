# Converge: MG-4049 (speckit-converge, 2026-12-23, slot 7, after the slot's targeted run)

Outcome: converged; tasks.md unchanged (T017's run is done: see the evidence line). Checked 8 FR, 3 SC, 7 acceptance
scenarios (US1 AC1-4, US2 AC1, US3 AC1-2), the edge cases of the spec and amendments/001.md (ac04-ac08), the plan's
touch-points, tasks T001-T019 and constitution I-VII. Judged by reading the code of combo/slot7-r2 (fix/recheck-studio-2
for these files); no script. Evidence: the slot's run of 2026-12-23: backlog.mg4049.ac01..ac08, test_open_progress,
core.workspace_open_progress, test_fault_corruption, the workspace, document and recovery tests and
governance.r6_test_honesty pass (governance.interface_index passes after the regenerated index, 4f06c801cc); the planted
faults, one plant build of 2026-12-23 (patch C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-all.patch, results and
logs in C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-run/plants.txt and plants-<switch>.log; the sources were
restored and `git grep MG_PLANT_ -- src include` finds nothing): MG_PLANT_MG4049 fails 7 of 8, MG_PLANT_MG4049_UPGRADE
ac04, ac05 and ac06, MG_PLANT_MG4049_OLDDAMAGED ac06, MG_PLANT_MG4049_START ac07, MG_PLANT_MG4049_WAIT ac08.

| Item | Met by (code / test) | Evidence | Gap |
|------|----------------------|----------|-----|
| FR-001 | src/gui/document.cpp:1097 (`checkSongFile` in attachImpl, after the lock and before the store opens), :1283-1336 (the workspace integrity report on its own read-only connection) | ac01 `damagedOlderVersion` (tests/gui/test_mg4049_damaged_song_guard.cpp:219) | none |
| FR-002 | document.cpp:1100-1105 (the lock is released, the store opens read-only), :1340-1343 `damageRefusal`, :171 (every store refused); :1333 (a check that could not run counts as damage); src/gui/mainwindow.cpp:1641-1660 `announceSongDamage` (status bar and one notice with the three ways on) | ac01: read-only, status "the song file is damaged", 1 notice naming read-only, restore and recovery copy | none |
| FR-003 | document.cpp:171, :1340-1343 (ws.health.corrupt, "Not stored: the song file is damaged") | ac01: the edit refused with that code and text | none |
| FR-004 | read-only store and released lock (document.cpp:1100-1106); no upgrade of a damaged old file (:1099 `oldDamagedRefusal`, :1255) | ac01, ac06, ac08: `songBytes` equal before and after | none |
| FR-005 | document.cpp:1120-1126 (`attachNewestIntact`, the shown version named); mainwindow.cpp notice "showing version" | ac02 `damagedNewestReadOnly` (tests/gui/test_mg4049_damaged_song_guard.cpp:258) | none |
| FR-006 | document.cpp:1121 (an intact song attaches as before) | ac03 `intactSongSaves` (tests/gui/test_mg4049_damaged_song_guard.cpp:282), ac05 `emptyFileOpens` (tests/gui/test_mg4049_damaged_song_guard.cpp:327) | none |
| FR-007 | the check is a step of the open (document.cpp:1097) on a std::async worker (:1299); the wait loop (:1323-1327) calls the open's wait callback; mainwindow.cpp:1559-1600 `songCheckWait` (after 500 ms "Checking the song file..." with Cancel, modal, a second open refused doc.open.busy) | ac03 (checked off the window thread); ac08 `checkShowsProgress` (tests/gui/test_mg4049_damaged_song_guard.cpp:419): the label, Cancel, 9 event ticks, doc.open.busy, Cancel ends the open doc.open.cancelled, no new file | none |
| FR-008 | tests/gui/test_mg4049_damaged_song_guard.cpp: the studio window offscreen, song folders made and damaged by the test, one planted fault per id | the eight slots; the plant run above | none |
| SC-001 | as FR-002/003/004 | ac01 | none |
| SC-002 | as FR-005 | ac02 | none |
| SC-003 | as FR-006/007 | ac03, ac08 | none |
| US1 AC4 (recovery copy outside the song folder) | `saveRecoveryCopy` | ac01: the file exists and is not under the song folder | none |
| Edge: older song upgraded, report again after the upgrade | document.cpp:1110-1112, :1239-1253 `recheckAfterUpgrade` | ac04 `olderSongUpgraded` (tests/gui/test_mg4049_damaged_song_guard.cpp:306) | none |
| Edge: old and damaged | document.cpp:1099, :1255 (refused, not upgraded, notice) | ac06 `oldAndDamagedRefused` (tests/gui/test_mg4049_damaged_song_guard.cpp:348) | none |
| Edge: a recent song opened from the start screen | mainwindow.cpp:172, :1555 (the one way to open), :1620-1621 | ac07 `recentSongShowsNotice` (tests/gui/test_mg4049_damaged_song_guard.cpp:379) | none |
| Constitution (offline, core Qt-free, no silent change of the person's data) | the check reads only; src/gui only | as above | none |


## Round 3 (reader K, C:/GIT/MidiGenesis-tmp/rechecks/round3-read-k.md), at combo/slot7-r2

Results are filled in from the round-3 run (logs in C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/round3/: targeted-clean.log, neighbours-clean.log, plant-<switch>.log, plants.txt). Run 2026-12-23 on combo/slot7-r2 b96424f2be: clean build rc=0, targeted 79 of 79, neighbours 66 of 66, five plants each red only where expected, restored build rc=0, `git grep MG_PLANT_` rc=1.

| Point | Met by (code / test) | Evidence | Result |
|---|---|---|---|
| FR-007: input only while the dialog is shown | src/gui/mainwindow.cpp:1571 (songCheckWait) and :1610 (the phase observer): user input only while the progress dialog is visible, otherwise paint only | ac08, ac10 | pass: ac08 and ac10 passed (targeted-clean.log, 79 of 79) |
| FR-007: one open at a time, every way | src/gui/document.cpp:818 (attachWorkspace refuses doc.open.busy while an open runs; the window's own guard stays) | ac09 newSongWayBusy (tests/gui/test_mg4049_damaged_song_guard.cpp:506): the New Song call during a held check is refused, nothing created, the open goes on | pass: ac09 passed (targeted-clean.log) |
| Amendment 001: no Cancel after an upgrade began | document.cpp:1133 (set before the store open that upgrades), :1106 (proceed honours no Cancel then); mainwindow.cpp:1608 (no Cancel button) | ac10 upgradeNotCancelled (:563): no Cancel shown, Escape and closing the dialog do not end the open, never "cancelled" | pass: ac10 passed (targeted-clean.log) |
| FR-002 exception (old and damaged) | amendments/001.md states it; contracts/damaged-song-open.md has rows for older, empty, old and damaged, cancelled, after an upgrade, busy; row 3 names the version in the notice | text | done (T023) |
| FR-008 plants | MG_PLANT_MG4049_BUSY (ac09 red expected), MG_PLANT_MG4049_UPCANCEL (ac10 red expected) | plant logs | pass: MG_PLANT_MG4049_BUSY fails only ac09 ('!during.ok()'); MG_PLANT_MG4049_UPCANCEL fails only ac10 (doc.open.cancelled after the upgrade began) (plants.txt); restored, grep rc=1 |
| T017 (neighbour run in t2) | test_document_workspace, core.workspace_open_progress, test_workspace_*, test_recovery_* in neighbours-clean.log | | pass: neighbours-clean.log 66 of 66 (test_document_workspace, core.workspace_open_progress, 25 test_workspace_*, 3 test_recovery_*) |
