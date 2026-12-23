# Contract: doors and the recovery question (MG-4350)

| # | Door | Recovery question | After-open steps | Test |
|---|---|---|---|---|
| 1 | start with the song (`--workspace`) | asked when the scan needs attention | once | startupWorkspace |
| 2 | start screen's recent song (`MainWindow::openSongWorkspace`) | asked the same way | once | startScreenRecent |
| 3 | second song in a window that shows one | not a door today: refused `doc.ws.attached` before any scan, nothing written (MG-4349's path) | - | - |
| 4 | quick start, new AI song (`StudioDocument::attachWorkspace` on a new folder) | not asked (clean scan) | once, through `workspaceAttached()` | newSongWay (a row for each) |
| 5 | reopen after a normal close on a draft branch | not asked | once; plan text of that branch in the editor; status names the branch and the way back to main | draftBranchClose |
| 6 | reopen after an outside writer (command, MCP, autonomous run) checkpointed another branch | not asked | opens on main | outsideCheckpointStaysMain |
| 7 | reopen after a stop on a draft branch (only notes stored there, or closed normally earlier) | asked once | that branch, its notes and its plan text | crashOnDraft, planTextAfterRecover |
| 8 | reopen after a version from outside on the same branch | asked once, with the reason "versions were stored after the last normal close" | once | outsideVersionSameBranch |
| 9 | first open after the update, last closed on a draft | not asked | opens on that draft | updatedSongDraftClose |
| 10 | first open after the update, really stopped, another branch closed from outside | asked once | main | updatedSongRealStop |
| 11 | a stopped song from the start screen, an unsaved song in the window | the question about the unsaved song first (MG-4349); Cancel: no recovery question, nothing touched; Discard: then asked once | once after Discard | unsavedSongFirst |

Answers: Recover -> writable, recovery marks written. Open read-only, Escape, closing the box -> read-only, nothing
written, asked again next time. Export -> a new `.mgproj` (never over an existing file), then read-only. Export that can't
write -> no file changed, read-only, status line and a warning notice "The song was not exported: <reason>"
(`StudioDocument::recoveryExportFailure()`).

Start mark: a stage checkpoint on every branch the window shows, written before the branch is remembered.

Order with MG-4349: its question about the song in the window -> MG-4049 busy guard -> scan and this question ->
attach -> MG-4349's journal clear (only after success) -> `workspaceAttached()`.

Not doors today (out of scope, not counted as passing): File > Open, dropping a folder, a double click, a second window
in one program.

Window without the question on (smoke test, tests that leave it off): recovers without asking, as MG-346 decided.
