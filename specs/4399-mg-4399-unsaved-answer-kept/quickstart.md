# Quickstart: MG-4399

Build `mg_studio_tests` and `mg_qt_tests`, then `ctest --preset agent-ninja-release -R "backlog.mg4399"`. All cases use the window, its
buttons and a stand-in model; nothing is sent over a network.

Planted faults (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4399-*.patch):

| Patch | Fault | Fails |
|---|---|---|
| no-retry-at-save | a save of the song doesn't try again | savedAfterAnEdit, closingAsksWithoutAPlaceToSave |
| no-retry-at-all | neither a save nor Edit > Retry save tries again, as before | savedWithTheSong, savedAfterAnEdit, closingAsksWithoutAPlaceToSave |
| no-retry-button | Edit > Retry save has no try of its own | none: the save that it reports already brings the try, so the line is a second route |
| only-same-version | no store after the song has moved on | savedAfterAnEdit |
| close-silent | the window doesn't ask | closingAsks, closingAsksWithoutAPlaceToSave, closingDuringARun (no song folder) |
| close-no-try | the close asks without trying first | closingSavesFirst |
| false-listed | the old text for an answer without a change | nothingToList |
| only-own-branch | nothing counts as unsaved where the session can't save | closingAsksWithoutAPlaceToSave |
| start-replaces | a new session replaces the unsaved answer | startKeepsTheAnswer |
| tools-at-the-end | a run with tools keeps its answers only at the end, as before | closingDuringARun (song folder), closingAsks (tools on) |
| run-close-silent | nothing counts as unsaved during a run, as before | closingDuringARun (no song folder) |
| cancel-drops-answers | a cancelled run drops what had arrived, as before | closingDuringAPaidRequest (an answer arrived), stoppingKeepsWhatArrived |
| decided-plan-counted | a decided plan still counts as unsaved, as before | decidedPlanIsNotUnsaved |
| any-folder | a session without a song folder counts as one of the folder opened next | otherSongKeepsItsOwn |
| request-close-silent | the close doesn't ask about a running paid request, as before | closingDuringAPaidRequest |

By hand: start a composer session, hold the song file with another program, wait for the answer, close the window.
