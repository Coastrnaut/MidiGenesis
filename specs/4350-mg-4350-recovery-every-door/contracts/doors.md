# Contract: doors and the recovery question (MG-4350)

| # | Door | Recovery question | After-open steps | Test |
|---|---|---|---|---|
| 1 | start with the song (`--workspace`) | asked when the scan needs attention | once | startupWorkspace |
| 2 | start screen's recent song (`MainWindow::openSongWorkspace`) | asked the same way | once | startScreenRecent |
| 3 | second song in a window that shows one | not a door today: refused `doc.ws.attached` before any scan, nothing written (MG-4349's path) | - | - |
| 4 | quick start, new AI song (`StudioDocument::attachWorkspace` on a new folder) | not asked (clean scan) | once, through `workspaceAttached()` | newSongWay |
| 5 | reopen after a normal close on a draft branch | not asked | once; plan text of that branch in the editor; status names the branch and the way back to main | draftBranchClose |
| 6 | reopen after an outside writer (command, MCP, autonomous run) checkpointed another branch | not asked | opens on main | outsideCheckpointStaysMain |

Answers: Recover -> writable, recovery marks written. Open read-only, Escape, closing the box -> read-only, nothing
written, asked again next time. Export -> a new `.mgproj` (never over an existing file), then read-only.

Order with MG-4349: its question about the song in the window -> MG-4049 busy guard -> scan and this question ->
attach -> MG-4349's journal clear (only after success) -> `workspaceAttached()`.

Not doors today (out of scope, not counted as passing): File > Open, dropping a folder, a double click, a second window
in one program.

Window without the question on (smoke test, tests that leave it off): recovers without asking, as MG-346 decided.
