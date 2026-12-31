# Quickstart: MG-5402

Automatic, no provider and no owner data:

```text
ctest --preset agent-ninja-release -R "core.mg5402_close_wait|test_mg5402_close_held_song"
ctest --preset agent-ninja-release -R "backlog.mg4399|backlog.mg2900|core.workspace_shutdown_standalone"
```

Expected: all pass. The first window test prints the allowed waits of each part of the close.

Red run on the older code (after the gate): put these files back to integ/g38 (1710715a7c) and keep the rest of the feature, so that the tests still compile:

- `src/gui/mainwindow.cpp`: red are firstQuestionComesSoon, editOnItsWayCounts, freeBetweenWrites (Retry save) and automaticSavesTryBriefly. shortHoldSavesAll and arrivingAnswerKeepsItsWait stay green: they guard what must not change.
- `src/orchestration/session_service.cpp`: red is `core.mg5402_close_wait` ("sessions with nothing to record").

By hand: open a song folder in the studio, make an edit, and hold the file `workspace.sqlite` with another SQLite program (`BEGIN IMMEDIATE`). Close the studio. "Changes not saved" comes after about 5 s. Let the file go and press Retry save: the studio closes.
