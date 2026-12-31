# Quickstart: MG-5402

Automatic, no provider and no owner data:

```text
ctest --preset agent-ninja-release -R "core.mg5402_close_wait|test_mg5402_close_held_song"
ctest --preset agent-ninja-release -R "backlog.mg4399|backlog.mg2900|core.workspace_shutdown_standalone"
```

Expected: all pass. The window cases run as two tests, test_mg5402_close_held_song and test_mg5402_close_held_song_2, every other case in each; childAsksThenWaits and childClosesAndWaits are skipped, because they are only the studios that two cases start and kill. The first window test prints the allowed waits of each part of the close.

Red run on the older code (after the gate): put these files back to integ/g38 (1710715a7c) and keep the rest of the feature, so that the tests still compile:

- `src/gui/mainwindow.cpp`: red are firstQuestionComesSoon, editOnItsWayCounts, freeBetweenWrites (Retry save), automaticSavesTryBriefly, automaticSaveComesLater, automaticSaveComesLaterOnTheWindowsThread, waitingEditIsKeptAtOnce, normalCloseLeavesNoFile, keptEditIsOfferedAfterAnEnd, endInTheFirstWait and putOffSaveRunsAtOnce. shortHoldSavesAll, editIsTriedOnceMore, discardedEditIsGone and arrivingAnswerKeepsItsWait stay green: they guard what must not change.
- `src/orchestration/session_service.cpp`: red is `core.mg5402_close_wait` ("sessions with nothing to record").

`src/gui/document.cpp` stays new: its new functions act only when the window calls them, so with the old window every new case meets the old behaviour, and the old file wouldn't fit the new header.

Planted faults (written, not run):

| Fault | Red |
|---|---|
| `mainwindow.cpp`: no `closeWait_.renew()` in the event filter | firstQuestionComesSoon (the second question's first write is allowed about 0 ms) |
| `mainwindow.cpp`: no `closeWait_.renew()` before the Retry's `shutdown`, and none in the filter | freeBetweenWrites |
| `document.cpp`: the wait for a save on its way isn't charged | editOnItsWayCounts |
| `document.cpp`: `heldWhileClosing` always answers false | automaticSavesTryBriefly, automaticSaveComesLater, automaticSaveComesLaterOnTheWindowsThread |
| `document.cpp`: due edits go to the writer thread without the look at the song (`planted/background-save-not-put-off.patch`) | automaticSaveComesLater; the case on the window's thread stays green |
| `mainwindow.cpp`: no `keepWaitingEdits()` when a question opens | waitingEditIsKeptAtOnce, normalCloseLeavesNoFile, keptEditIsOfferedAfterAnEnd |
| `mainwindow.cpp`: no `keepWaitingEdits()` at the start of a close | endInTheFirstWait; editOnItsWayCounts and freeBetweenWrites (one write fewer) |
| `write_wait.h`: later writes get no short wait (`laterMs` 0; `planted/later-writes-without-short-wait.patch`) | core.mg5402_close_wait |
| `write_wait.h`: `waited` counts the overrun too (`std::max<std::int64_t>(0, ms)`) | core.mg5402_close_wait ("shortWaitsEnd" with late ends) |
| `write_wait.h`: the short waits have no end | core.mg5402_close_wait ("shortWaitsEnd") |
| `document.cpp`: `setClosing(false)` does not start the save (`planted/save-not-started-when-staying.patch`) | putOffSaveRunsAtOnce |
| `mainwindow.cpp`: no `giveUpUnsavedEdits()` after "Close anyway (discard)" | discardedEditIsGone |
| `document.cpp`: `heldWhileClosing` answers false after its own busy answer, so the save runs and fails | automaticSaveComesLater, automaticSaveComesLaterOnTheWindowsThread |
| `write_wait.h`: nothing is charged in `withWriteWait` | core.mg5402_close_wait, firstQuestionComesSoon |
| `store.h`: `~SharedWriteWait` doesn't put the wait back | core.mg5402_close_wait |
| `session_service.cpp`: the read before the write is left out | core.mg5402_close_wait |

By hand: open a song folder in the studio, make an edit, and hold the file `workspace.sqlite` with another SQLite program (`BEGIN IMMEDIATE`). Close the studio. "Changes not saved" comes after about 5 to 6 s. Let the file go and press Retry save: the studio closes.
