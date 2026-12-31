# Converge (first look, the builder's own): MG-1835

2026-12-31, branch feat/mg-1835-time-shown, code at 67c6f05801 (main 551da37395 merged). By reading only: nothing was built or run on this branch.

"Core" is `backlog.cap_0330.ac01_measure_confirmed_save_time_during_a`, "clock" is `test_mg1835_save_time`, "window" is `test_mg1835_time_shown`.

| Item | Where | Test | State |
|---|---|---|---|
| FR-001 | `SaveTracker::confirmedAt` in src/workspace/durability.cpp; `confirmTime` in src/workspace/autosave.cpp; the studio's clock at three places in src/gui/document.cpp | core (1500/500, 1900/900), clock (after opening, new options, a switch) | written, not run |
| FR-002 | saving never touches the playback state | core (audition unchanged), window (savedByItselfWhileTheSongPlays) | written, not run |
| FR-003 | `confirmedAt` takes a time in the saved state only | core (failure, refusal, in flight) | written, not run |
| FR-004 | src/workspace/save_resolution.cpp; `confirmArrived` in autosave.cpp | core (read-back, the mark goes with the next save) | written, not run |
| FR-005 | no clock, no time fields | core | written, not run |
| FR-006 | no writer in the diff; the badge text is unchanged | core (badge text); the rest read in the diff | written, not run |
| FR-007 | autosave.cpp takes the time before newer edits are marked | core (pending edit, edit during a save) | written, not run |
| FR-008 | `updateSaveBadge` in src/gui/mainwindow.cpp; `lastSavedAtMs`, `savedSinceOpening` in document.cpp | window (nothingSavedYet, eachBranchHasItsOwnTime, aSwitchAloneIsNoSave, aClassicSongHasNeitherSentence) | written, not run |
| FR-009 | `lastSavedAtMs` | window (failedSaveKeepsTheTimeOfTheGoodOne, failedFirstSaveIsNoSave) | written, not run |
| FR-010 | `noteStored` in src/workspace/service.cpp and private_present.cpp, after every commit that succeeded; an album run shares the notes of the window's service (`storedHereNotes`) | window (undoIsASave, theAlbumLoopSaves); Redo, an accepted result, a restore and a merge have no case of their own | written, not run |
| FR-011 | only versions that this window's service stored are noted | window (anotherProgramsVersionIsNoSave) | written, not run |

When only another branch was saved since the opening, the branch shown has neither sentence. FR-008 leaves that case open; the tooltip then says what it
said before.

Expected on the test commits: core and clock do not compile on 4de3f073c0; the window test finds no sentence on 04b71967d8, and its later cases fail on
3c85c2904e. The code is 96401fc29d, ec06a1bd53 and af4138daf6.

After the outside converge (closeout/converge-group-3-outside.md, findings 5 and 8): the versions of an album run count (T012), and the clarification
about a switch of branch says what FR-008 says.

Open: every box, for a reader or a log, and the owner's yes to the two sentences and the guide paragraph.
