# Quickstart: MG-5402

Automatic, no provider and no owner data:

```text
ctest --preset agent-ninja-release -R "core.mg5402_close_wait|test_mg5402_close_held_song"
ctest --preset agent-ninja-release -R "backlog.mg4399|backlog.mg2900|core.workspace_shutdown_standalone"
```

Expected: all pass. The first window test prints the allowed waits of each part of the close.

Red run on the older code: put `src/gui/mainwindow.cpp`, `src/gui/document.cpp`, `src/gui/studio_shell.cpp` and `src/orchestration/session_service.cpp` back to their content before this feature where they still compile with the new headers; see tasks.md for the exact way.

By hand: open a song folder in the studio, make an edit, and hold the file `workspace.sqlite` with another SQLite program (`BEGIN IMMEDIATE`). Close the studio. "Changes not saved" comes after about 5 s. Let the file go and press Retry save: the studio closes.
