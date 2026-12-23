# Converge: MG-4350 (the recovery question and the after-open steps from every door, with the repair of 2026-12-23)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/.

| Item | Code | Test | Result |
|---|---|---|---|
| FR-001 one place for every door | src/gui/mainwindow.cpp:159, src/gui/document.cpp:982 | tests/gui/test_mg4350_recovery_every_door.cpp:390 startupWorkspace; tests/gui/test_mg4350_recovery_every_door.cpp:404 startScreenRecent; tests/gui/test_mg4350_recovery_every_door.cpp:458 newSongWay | not run yet |
| FR-002 one question, before anything is written | src/gui/document.cpp:1406 | tests/gui/test_mg4350_recovery_every_door.cpp:404 startScreenRecent; tests/gui/test_mg4350_recovery_every_door.cpp:567 recoverThroughRecent | not run yet |
| FR-003 read-only, Escape and Export never block the open | src/gui/document.cpp:1426, src/gui/mainwindow.cpp:1777 | tests/gui/test_mg4350_recovery_every_door.cpp:404 startScreenRecent; tests/gui/test_mg4350_recovery_every_door.cpp:647 exportNotWritten | not run yet |
| FR-004 the after-open steps, once | src/gui/mainwindow.cpp:1750 | tests/gui/test_mg4350_recovery_every_door.cpp:458 newSongWay | not run yet |
| FR-005 the branch last shown; a song without the memory | src/gui/document.cpp:1258, src/gui/document.cpp:1235 | tests/gui/test_mg4350_recovery_every_door.cpp:477 draftBranchClose; tests/gui/test_mg4350_recovery_every_door.cpp:504 outsideCheckpointStaysMain; tests/gui/test_mg4350_recovery_every_door.cpp:676 updatedSongDraftClose; tests/gui/test_mg4350_recovery_every_door.cpp:700 updatedSongRealStop | not run yet |
| FR-006 plan text and the branch in the status | src/gui/mainwindow.cpp:1750 | tests/gui/test_mg4350_recovery_every_door.cpp:477 draftBranchClose; tests/gui/test_mg4350_recovery_every_door.cpp:594 planTextAfterRecover | not run yet |
| FR-007 order with MG-4349 | PLAN order in attachWorkspace, src/gui/document.cpp:982 | tests/gui/test_mg4350_recovery_every_door.cpp:366 unsavedSongFirst; backlog.mg_4349.* | not run yet |
| FR-008 the person's way, one plant per part | C:/GIT/MidiGenesis-tmp/spec-handover/planted-4350-*.patch | each patch fails the case that quickstart.md names | not run yet |
| FR-009 start mark on every shown branch | src/gui/document.cpp:1272 | tests/gui/test_mg4350_recovery_every_door.cpp:528 crashOnDraft | not run yet |
| FR-010 the guide | docs/guides/professional.md:147, docs/guides/troubleshooting.md | by reading | not run yet |
| SC-001 2 doors ask once | as FR-001, FR-002 | tests/gui/test_mg4350_recovery_every_door.cpp:390 startupWorkspace; tests/gui/test_mg4350_recovery_every_door.cpp:404 startScreenRecent | not run yet |
| SC-002 nothing written, asked again | as FR-003 | tests/gui/test_mg4350_recovery_every_door.cpp:404 startScreenRecent | not run yet |
| SC-003 New Song ways | as FR-004 | tests/gui/test_mg4350_recovery_every_door.cpp:458 newSongWay (a row for each way, by its own buttons) | not run yet |
| SC-004 a close on a draft; an outside checkpoint | as FR-005 | tests/gui/test_mg4350_recovery_every_door.cpp:477 draftBranchClose; tests/gui/test_mg4350_recovery_every_door.cpp:504 outsideCheckpointStaysMain | not run yet |
| SC-005 every plant fails its case | C:/GIT/MidiGenesis-tmp/spec-handover/planted-4350-*.patch | quickstart.md | not run yet |
| SC-006 a stop on a draft | as FR-009 | tests/gui/test_mg4350_recovery_every_door.cpp:528 crashOnDraft | not run yet |
| SC-007 Export that can't write, 2 of 2 | as FR-003 | tests/gui/test_mg4350_recovery_every_door.cpp:647 exportNotWritten | not run yet |
| SC-008 first open after the update | as FR-005 | tests/gui/test_mg4350_recovery_every_door.cpp:676 updatedSongDraftClose; tests/gui/test_mg4350_recovery_every_door.cpp:700 updatedSongRealStop | not run yet |
| Edge: a second song in the window | refused before any scan | tests/gui/test_mg4350_recovery_every_door.cpp:432 secondSongInWindow | not run yet |
| Edge: a version from outside on the same branch | src/workspace/startup_recovery.cpp | tests/gui/test_mg4350_recovery_every_door.cpp:618 outsideVersionSameBranch | not run yet |

Open: which text the public page gives for the reason "versions were stored after the last normal close" (MG-4406).
