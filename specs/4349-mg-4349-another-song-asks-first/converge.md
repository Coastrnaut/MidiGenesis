# Converge: MG-4349, another song asks first

Line numbers are those of commit d3f7afb6c1. Tests are slots of tests/gui/test_other_song_asks.cpp ("ways" = all 8 ways of FR-001);
they run as `test_other_song_asks` and `backlog.mg_4349.ac01` to `ac05`. Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/mg4349/.

| Item | Met by | Test |
|---|---|---|
| FR-001 | src/gui/document.cpp:642 (Open, library project, recent file) and :903 (recent folder, New song, both AI ways); src/gui/mainwindow.cpp:2446 (library bundle), :2211 and :2343 (song text, Import MIDI) | cancelKeepsTheSong (ways), importSaysThatUndoBringsItBack |
| FR-002 | document.cpp:631 `askForOtherSong`, called by the only two functions that open a project or a folder; hook set once in mainwindow.cpp:787 | the ways have no question of their own; plants load-without-door and attach-without-door |
| FR-003 | mainwindow.cpp:2187-2188; the question comes before any change in document.cpp:642 and :903 | cancelKeepsTheSong (song, Undo, Redo, star, path, journal bytes), escapeKeepsTheSong |
| FR-004 | mainwindow.cpp:2193-2198 | saveStoresTheSongFirst, failedSaveStopsTheWay (ways; unwritable file and no file) |
| FR-005 | mainwindow.cpp:2169 (`undoBringsItBack`), :787 without Undo, :2163 and :2446 with Undo | discardSaysTheTruth (ways: words compared with what Undo does), importSaysThatUndoBringsItBack |
| FR-006 | mainwindow.cpp:2184-2185 | escapeKeepsTheSong |
| FR-007 | document.cpp:632 (nothing unsaved, folder song); :638-639 (file read before the question); mainwindow.cpp:2176 and :3000 (empty song of File > New) | savedSongIsNotAsked (ways), damagedProjectIsNotAsked, damagedFolderAfterDiscardLosesNothing, newEmptySongAfterASavedOneIsNotAsked, newEmptySongAfterDiscardIsAskedAbout |
| FR-008 | mainwindow.cpp:2191 (asks again), :2194-2198 (stops) | songChangedMeanwhileIsAskedAbout, songChangedWhileTheFileIsChosen |
| FR-009 | document.cpp:641 through `loadSong`: waiting edits are stored first, then the project; refused with the reason otherwise | folderSongStoresWaitingEditsFirst, folderSongKeepsWaitingEditsWhenTheyCannotBeStored |
| FR-010 | src/gui/ai_new_song_window.cpp `storeChartSong` (writeSongFolder, then attachWorkspace); src/gui/studio_shell.cpp:2119 `tellSongKept` | keptAiSongCanBeOpened (both AI ways: stored when the question comes, folder named, in the recent songs) |
| FR-011 | ai_new_song_window.cpp `storeChartSong`: same person, model and import call as before | keptAiSongCanBeOpened (same model as a song opened at once); test_mg4146_ai_authorship newSongWindowNamesModel, factoryOpenNamesModel |
| FR-012 | document.cpp:655 and :906, after the other song is shown; `clearJournal` leaves a journal this window did not write | discardSaysTheTruth, anotherWindowsJournalStays |
| FR-013 | src/gui/quick_start_wizard.cpp:301-308 | cancelledNewSongLeavesNoFolder |
| FR-014 | docs/guides/quickstart.md:144 and :477; docs/guides/troubleshooting.md:71 and :217 | read |
| SC-001 | 8 of 8 (before: 0 of 8, 03-red-unchanged.log) | cancelKeepsTheSong |
| SC-002 | 8 of 8 saved exactly; 0 of 8 shown after a failed Save | saveStoresTheSongFirst, failedSaveStopsTheWay |
| SC-003 | 8 of 8 | discardSaysTheTruth |
| SC-004 | every note, both AI ways | keptAiSongCanBeOpened |
| SC-005 | 0 questions on 8 ways | savedSongIsNotAsked |
| US1 scenarios 1, 2 | as FR-003, FR-007 | cancelKeepsTheSong, savedSongIsNotAsked |
| US2 scenarios 1, 2 | as FR-004 | saveStoresTheSongFirst, failedSaveStopsTheWay |
| US3 scenarios 1, 2 | as FR-005 | discardSaysTheTruth, importSaysThatUndoBringsItBack |
| US4 scenario 1 | as FR-010, FR-011 | keptAiSongCanBeOpened |
| US4 scenario 2 | ai_new_song_window.cpp: the reasons before `attachWorkspace` | aiSongThatCannotBeStoredAsksNothing |

## Not covered

- A song text (File > Import, song text) with the question is read, not tested here; it calls the same function as Import MIDI.
- A song folder that opens read-only, or an AI song while a song folder is open, behaves as before; the second is another id.
- Linux and macOS runs: by CI.
