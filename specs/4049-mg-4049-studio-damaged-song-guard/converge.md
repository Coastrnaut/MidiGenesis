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
