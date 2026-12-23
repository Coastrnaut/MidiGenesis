# Quickstart: MG-4399

Build `mg_studio_tests` and `mg_qt_tests`, then `ctest --preset agent-ninja-release -R "backlog.mg4399"`. All cases use the window, its
buttons and a stand-in model; nothing is sent over a network.

Planted faults (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4399-*.patch):

| Patch | Fault | Fails |
|---|---|---|
| no-retry | a save of the song doesn't try again | savedWithTheSong, savedAfterAnEdit |
| only-same-version | no store after the song has moved on | savedAfterAnEdit |
| close-silent | the window doesn't ask | closingAsks |
| close-no-try | the close asks without trying first | closingSavesFirst |
| false-listed | the old text for an answer without a change | nothingToList |
| only-own-branch | nothing counts as unsaved where the session can't save | closingAsksWithoutAPlaceToSave |
| start-replaces | a new session replaces the unsaved answer | startKeepsTheAnswer |

By hand: start a composer session, hold the song file with another program, wait for the answer, close the window.
