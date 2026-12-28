# How to check it

    ctest --preset agent-ninja-release -R "^(test_recording_belongs_to_song|test_midi_recording|test_close_asks_about_a_take|test_other_song_asks|test_song_not_replaced|backlog\.mg_4499\..*)$"

| Requirement | Test slot (`test_recording_belongs_to_song`) | Planted fault that turns it red |
|---|---|---|
| FR-001, SC-001 | everyWayAsksAboutTheTake (one row per way), noQuestionWhenNothingCanOpen | `askForOtherSong` asks only for an unsaved song |
| FR-001 (order) | keptTakeThenSongQuestion | the song is asked about first |
| FR-002 | theQuestionNamesNotesAndTrack | the words for closing are used |
| FR-003 | runningTakeStopsThenAsks, emptyTakeAsksNothing | the running recording isn't stopped |
| FR-004 | goBackOpensNothing, refusedKeepOpensNothing (locked track) | opening goes on after a refused Keep |
| FR-005, SC-002 | otherSongEndsTheArm, undoToAnotherSongEndsTheArm | the arm looks only for the track number |
| FR-005 (branch) | branchWithAnotherSongEndsTheArm | the arm looks only at `songLoaded` |
| FR-005 (same song) | sameSongKeepsTheArm (edit, Undo, save, branch) | the arm ends at every change |
| FR-006, SC-003 | keepNeverWritesIntoAnotherSong | the song isn't compared |
| FR-006 (earlier session) | versionOfAnEarlierSessionIsAnotherSong | unknown counts as the song shown |
| FR-007 | notesFollowTheirOwnTempo, whatIsHeardKeepsItsTempo, tempoEditOfTheSameSongCounts | the tempo of the song shown is used |
| FR-008 | composedSongWaitsForTheTake, secondComposeWhileOneIsMade, folderThatCantBeWrittenSaysSo, lockedTrackStillSaysWhereTheSongIs | the composed song is put in place |
| FR-008 (two) | twoUnderWayAreBothKept | the second takes the place of the first |
| FR-004 (text) | keptThenCancelDoesntSayUnchanged | the usual text |
| FR-009 | noTakeAsksAsBefore | the question comes always |
| FR-010 | read the paragraph in docs/guides/professional.md | the paragraph is missing |

No planted fault was run; each needs the owner's yes.

By hand (needs a MIDI keyboard): record a few notes, stop, open a recent song.
