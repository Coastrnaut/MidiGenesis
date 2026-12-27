# MG-4434 converge (2026-12-23)

Read spec.md, plan.md, tasks.md, src/gui/mainwindow.{h,cpp}, tests/gui/test_save_keeps_the_song.cpp, tests/qt/CMakeLists.txt and
docs/guides/quickstart.md. By reading and `cl /Zs` only: nothing was built or run on this branch, so "met" means that the code does it and a test
asks for it, not that the test has passed. Constitution: no change to `mg_core`, no request to a provider, no song text in a message.

| Item | Code | Test | Result |
|---|---|---|---|
| FR-001 file first, compare, then write | `saveSongAskedAbout` | closingKeepsTheSong, newKeepsTheSong, firstSaveKeepsTheSong; test_other_song_asks songChangedWhileTheFileIsChosen | met |
| FR-002 one shared way | used by `saveCommand`, `closeEvent`, `newSongCommand`, `askBeforeOtherSong`; no other caller of `askSavePath` | as FR-001 | met |
| FR-003 nothing written, closed or replaced | the refusal comes before any write | `firstSongKept` in the slots of FR-001, chosenFileIsNotTouched | met |
| FR-004 words | `saveSongAskedAbout`, `notSavedText` | exact words in the slots of FR-001 | met |
| FR-005 an answer about another song does not count | `askAboutShownSong` | questionComesAgain (8 rows: closing and File > New, Save and Discard, without and with a file) | met |
| FR-006 no file, or not writable | `closeEvent` with `notSavedText`; File > New keeps MG-1672's words | closingWithoutAFileSaysWhy; test_new_song_unsaved | met |
| FR-007 no change: as today, and in the library | `saveProjectAs` | closingWithoutAChangeSaves, newWithoutAChangeSaves | met |
| FR-008 a song with a file; a song folder | own path in `saveSongAskedAbout`; the folder parts are unchanged | songWithAFileIsWrittenThere; the present tests of song folders | met |
| FR-009 guide | docs/guides/quickstart.md, both places | - | met |
| FR-010 other places | list in the spec, read in the code; none loses the song shown | exportsLeaveTheSongUnsaved (3 of the 11) | met |
| SC-001 to SC-004 | as FR-001, FR-005, FR-007 | the same slots; the fourth way in test_other_song_asks | open until the run (T015) |
| SC-005 | as FR-010 | by reading, 3 by test | met |

Outcome: no missing work in the code. Open: T014 (each planted fault seen red) and T015 (the run), both in the integration build.
