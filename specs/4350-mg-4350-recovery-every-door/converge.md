# Converge: MG-4350 (the recovery question and the after-open steps from every door, with the repair of 2026-12-23)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/.

| Item | Code | Test | Result |
|---|---|---|---|
| FR-001 one place for every door | src/gui/mainwindow.cpp:159, src/gui/document.cpp:982 | tests/gui/test_mg4350_recovery_every_door.cpp:392 startupWorkspace; tests/gui/test_mg4350_recovery_every_door.cpp:406 startScreenRecent; tests/gui/test_mg4350_recovery_every_door.cpp:460 newSongWay | pass (own-3.log, plants-table.txt) |
| FR-002 one question, before anything is written | src/gui/document.cpp:1406 | tests/gui/test_mg4350_recovery_every_door.cpp:406 startScreenRecent; tests/gui/test_mg4350_recovery_every_door.cpp:569 recoverThroughRecent | pass (own-3.log, plants-table.txt) |
| FR-003 read-only, Escape and Export never block the open | src/gui/document.cpp:1426, src/gui/mainwindow.cpp:1777 | tests/gui/test_mg4350_recovery_every_door.cpp:406 startScreenRecent; tests/gui/test_mg4350_recovery_every_door.cpp:649 exportNotWritten | pass (own-3.log, plants-table.txt) |
| FR-004 the after-open steps, once | src/gui/mainwindow.cpp:1750 | tests/gui/test_mg4350_recovery_every_door.cpp:460 newSongWay | pass (own-3.log, plants-table.txt) |
| FR-005 the branch last shown; a song without the memory | src/gui/document.cpp:1258, src/gui/document.cpp:1235 | tests/gui/test_mg4350_recovery_every_door.cpp:479 draftBranchClose; tests/gui/test_mg4350_recovery_every_door.cpp:506 outsideCheckpointStaysMain; tests/gui/test_mg4350_recovery_every_door.cpp:678 updatedSongDraftClose; tests/gui/test_mg4350_recovery_every_door.cpp:702 updatedSongRealStop | pass (own-3.log, plants-table.txt) |
| FR-006 plan text and the branch in the status | src/gui/mainwindow.cpp:1750 | tests/gui/test_mg4350_recovery_every_door.cpp:479 draftBranchClose; tests/gui/test_mg4350_recovery_every_door.cpp:596 planTextAfterRecover | pass (own-3.log, plants-table.txt) |
| FR-007 order with MG-4349 | PLAN order in attachWorkspace, src/gui/document.cpp:982 | tests/gui/test_mg4350_recovery_every_door.cpp:368 unsavedSongFirst; backlog.mg_4349.* | pass (own-3.log); backlog.mg_4349.ac02 needs the repair of MG-4349, which is on the joint branch |
| FR-008 the person's way, one plant per part | C:/GIT/MidiGenesis-tmp/spec-handover/planted-4350-*.patch | each patch fails the case that quickstart.md names | open: no-old-close and outside-version-silent have no result yet; the others are caught (plants-table.txt, plants-table-2.txt) |
| FR-009 start mark on every shown branch | src/gui/document.cpp:1272 | tests/gui/test_mg4350_recovery_every_door.cpp:530 crashOnDraft | pass (own-3.log, plants-table.txt) |
| FR-010 the guide | docs/guides/professional.md:147, docs/guides/troubleshooting.md | by reading | read; the docs tests have not run on this branch |
| SC-001 2 doors ask once | as FR-001, FR-002 | tests/gui/test_mg4350_recovery_every_door.cpp:392 startupWorkspace; tests/gui/test_mg4350_recovery_every_door.cpp:406 startScreenRecent | pass (own-3.log, plants-table.txt) |
| SC-002 nothing written, asked again | as FR-003 | tests/gui/test_mg4350_recovery_every_door.cpp:406 startScreenRecent | pass (own-3.log, plants-table.txt) |
| SC-003 New Song ways | as FR-004 | tests/gui/test_mg4350_recovery_every_door.cpp:460 newSongWay (a row for each way, by its own buttons) | pass (own-3.log, plants-table.txt) |
| SC-004 a close on a draft; an outside checkpoint | as FR-005 | tests/gui/test_mg4350_recovery_every_door.cpp:479 draftBranchClose; tests/gui/test_mg4350_recovery_every_door.cpp:506 outsideCheckpointStaysMain | pass (own-3.log, plants-table.txt) |
| SC-005 every plant fails its case | C:/GIT/MidiGenesis-tmp/spec-handover/planted-4350-*.patch | quickstart.md | open, as FR-008 |
| SC-006 a stop on a draft | as FR-009 | tests/gui/test_mg4350_recovery_every_door.cpp:530 crashOnDraft | pass (own-3.log, plants-table.txt) |
| SC-007 Export that can't write, 2 of 2 | as FR-003 | tests/gui/test_mg4350_recovery_every_door.cpp:649 exportNotWritten | pass (own-3.log, plants-table.txt) |
| SC-008 first open after the update | as FR-005 | tests/gui/test_mg4350_recovery_every_door.cpp:678 updatedSongDraftClose; tests/gui/test_mg4350_recovery_every_door.cpp:702 updatedSongRealStop | pass (own-3.log, plants-table.txt) |
| Edge: a second song in the window | refused before any scan | tests/gui/test_mg4350_recovery_every_door.cpp:434 secondSongInWindow | pass (own-3.log, plants-table.txt) |
| Edge: a version from outside on the same branch | src/workspace/startup_recovery.cpp | tests/gui/test_mg4350_recovery_every_door.cpp:620 outsideVersionSameBranch | pass (own-3.log, plants-table.txt) |

Open: which text the public page gives for the reason "versions were stored after the last normal close" (MG-4406).
