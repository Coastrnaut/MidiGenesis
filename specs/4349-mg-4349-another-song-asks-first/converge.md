# Outside converge: MG-4349

date 2026-12-24
commit fc642405e1
batch batch-01
outcome converged (0)

Entry points (studio window actions): File > Open `src/gui/mainwindow.cpp:953-956` -> `openProject` :1688 -> `src/gui/document.cpp:845` load -> :849 `askForOtherSong` (:838-842) -> hook set at mainwindow.cpp:904 -> `askBeforeOtherSong` mainwindow.cpp:2670-2698.
Recent file/folder: `src/gui/start_screen.cpp:297-300` -> `openSongWorkspace` (mainwindow.cpp:1899 `attachWorkspace`) or `openProject`; `attachWorkspace` -> document.cpp:1138 `askForOtherSong` before the folder is touched.
Library: mainwindow.cpp:581 `openRequested` -> :2942 `openLibraryEntry` -> :2943 openProject (project) or :2954 `askBeforeOtherSong(..., true)` (bundle).
File > New: mainwindow.cpp:952 `newSongCommand` (untouched-new-song token :3521, checked :2676). File > New song...: `src/gui/studio_shell.cpp:1908` -> `src/gui/quick_start_wizard.cpp:302` attachWorkspace.
AI song: `src/gui/ai_new_song_window.cpp:125` -> :163 `storeChartSong` (folder written, then :193 attachWorkspace) -> `songKept` -> `src/gui/studio_shell.cpp:1362`/`:2197` tellSongKept. Several-songs view (factory): studio_shell.cpp:2038-2041 storeChartSong.
Import MIDI / song text: mainwindow.cpp:2622 `askAboutUnsavedSong` -> :2623 askBeforeOtherSong(..., true).
Tests drive the real actions (`actionOpen`, `actionStartScreen`, `actionNewSong`, `actionNew` triggered: tests/gui/test_other_song_asks.cpp:231-265, ways list :137). Registration: `tests/qt/CMakeLists.txt:997-1009`.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|------|------|------|------|------|
| FR-001 | all chains above | backlog.mg_4349.ac01 (cancelKeepsTheSong, 8 ways); tier_gate; Passed; test_other_song_asks; tier_gate; Passed | "The song has unsaved changes." checked (`words()`) | no |
| FR-002 | one hook: document.cpp:838 called by load :849 and attachWorkspace :1138; set once mainwindow.cpp:904 | backlog.mg_4349.ac01; Passed | n/a | no |
| FR-003 | mainwindow.cpp:2688-2689 | backlog.mg_4349.ac01 (cancelKeepsTheSong :388, escapeKeepsTheSong :415); Passed | "Nothing was opened; the song in the window is as it was." checked (:398, :424); "Import cancelled; the song is unchanged." (:2625) checked by importSaysThatUndoBringsItBack (ac03) | no |
| FR-004 | mainwindow.cpp:2694-2695 `saveSongAskedAbout` / not_saved | backlog.mg_4349.ac02 (saveStoresTheSongFirst, failedSaveStopsTheWay, sameFileShowsTheSavedSong, fileUnreadableAfterTheQuestionKeepsTheSong); Passed | "Not saved: ... Nothing was opened." checked (:593) | no |
| FR-005 | mainwindow.cpp:2682-2684; true for :904 (load), true for :2623, :2954 | backlog.mg_4349.ac03 (discardSaysTheTruth :606, importSaysThatUndoBringsItBack :627); Passed | "Undo still brings the current song back" / "Undo cannot bring them back" checked against Undo (:622-623) | no |
| FR-006 | mainwindow.cpp:2685-2686 | backlog.mg_4349.ac01 (escapeKeepsTheSong); Passed | n/a | no |
| FR-007 | document.cpp:839 (`ws_`, `!dirty_`); load reads the file before asking :846-847; mainwindow.cpp:2676 untouched new song | backlog.mg_4349.ac01 (savedSongIsNotAsked, damagedProjectIsNotAsked, newEmptySong*); ac03 (damagedFolderAfterDiscardLosesNothing); Passed | n/a | no |
| FR-008 | mainwindow.cpp:2690-2692 (token compared, ask again); saveSongAskedAbout(asked) | backlog.mg_4349.ac01 (songChangedMeanwhileIsAskedAbout); ac02 (songChangedWhileTheFileIsChosen); Passed | "Not saved: the song changed" checked | no |
| FR-009 | document.cpp:848 `loadSong` for an attached song | backlog.mg_4349.ac05 (folderSongStoresWaitingEditsFirst, folderSongKeepsWaitingEditsWhenTheyCannotBeStored); Passed | n/a | no |
| FR-010 | ai_new_song_window.cpp:163-200 (write folder, then attach; notOpened text :195-196); studio_shell.cpp:2197 | backlog.mg_4349.ac04 (keptAiSongCanBeOpened); Passed | "The new song is saved in %1, but not opened. ... recent songs (File > Start screen...)." checked by ac04 (folder named) | no |
| FR-011 | ai_new_song_window.cpp:125 passes `model`; studio_shell.cpp:2038 "claude", model | backlog.mg_4349.ac04; test_mg4146_ai_authorship; tier_gate; Passed | n/a | no |
| FR-012 | document.cpp:871 `clearJournal` after `projectOpened` (and the folder path); journal ownership `journalWritten_` :878 | backlog.mg_4349.ac03 (discardSaysTheTruth, anotherWindowsJournalStays); Passed | n/a | no |
| FR-013 | quick_start_wizard.cpp:301-308 | backlog.mg_4349.ac01 (cancelledNewSongLeavesNoFolder); Passed | "%1 No song folder was made; your draft is kept." checked by that slot | no |
| FR-014 | n/a (doc only): docs/guides/quickstart.md:153-155 (and :506-508), docs/guides/troubleshooting.md:76 (and :230) | none (no docs test reads these lines) | text present | no |
| SC-001 | as FR-003 | backlog.mg_4349.ac01; Passed | checked | no |
| SC-002 | as FR-004 | backlog.mg_4349.ac02; Passed | checked | no |
| SC-003 | as FR-005 | backlog.mg_4349.ac03; Passed | checked | no |
| SC-004 | as FR-010 | backlog.mg_4349.ac04; Passed | n/a | no |
| SC-005 | as FR-007 | backlog.mg_4349.ac01 (savedSongIsNotAsked); Passed | n/a | no |
| SC-006 | as FR-001/FR-002, FR-014 | backlog.mg_4349.ac01; Passed; pages read | n/a | no |

## Gaps

None. Notes: `tests/docs/user_flows/user-flows.tsv:16` (W7-57) still says File > New "replaces the song without asking", which this feature changed: a stale row for the lead, not in this spec's scope. The song-text import way is not driven by its own test (shares askAboutUnsavedSong with Import MIDI).

## Earlier converge (author's, kept)

# Converge: MG-4349, another song asks first

Line numbers are those of commit 4aaa3dca4d; the rows FR-008 and SC-006 were changed after it. Tests are slots of tests/gui/test_other_song_asks.cpp ("ways" = all 8 ways of FR-001);
they run as `test_other_song_asks` and `backlog.mg_4349.ac01` to `ac05`. Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/mg4349/.

| Item | Met by | Test |
|---|---|---|
| FR-001 | src/gui/document.cpp:642 (Open, library project, recent file) and :903 (recent folder, New song, both AI ways); src/gui/mainwindow.cpp:2446 (library bundle), :2211 and :2343 (song text, Import MIDI) | cancelKeepsTheSong (ways), importSaysThatUndoBringsItBack |
| FR-002 | document.cpp:631 `askForOtherSong`, called by the only two functions that open a project or a folder; hook set once in mainwindow.cpp:787 | the ways have no question of their own; plants load-without-door and attach-without-door |
| FR-003 | mainwindow.cpp:2187-2188; the question comes before any change in document.cpp:642 and :903 | cancelKeepsTheSong (song, Undo, Redo, star, path, journal bytes, the words), escapeKeepsTheSong |
| FR-004 | mainwindow.cpp:2193-2198 | saveStoresTheSongFirst, failedSaveStopsTheWay (ways; unwritable file and no file) |
| FR-005 | mainwindow.cpp:2169 (`undoBringsItBack`), :787 without Undo, :2163 and :2446 with Undo | discardSaysTheTruth (ways: words compared with what Undo does), importSaysThatUndoBringsItBack |
| FR-006 | mainwindow.cpp:2184-2185 | escapeKeepsTheSong |
| FR-007 | document.cpp:632 (nothing unsaved, folder song); :638-639 (file read before the question); mainwindow.cpp:2176 and :3000 (empty song of File > New) | savedSongIsNotAsked (ways), damagedProjectIsNotAsked, damagedFolderAfterDiscardLosesNothing, newEmptySongAfterASavedOneIsNotAsked, newEmptySongAfterDiscardIsAskedAbout |
| FR-008 | src/gui/mainwindow.cpp `askBeforeOtherSong`: asks again; chooses the file, compares the song, and only then saves | songChangedMeanwhileIsAskedAbout, songChangedWhileTheFileIsChosen |
| FR-009 | document.cpp:641 through `loadSong`: waiting edits are stored first, then the project; refused with the reason otherwise | folderSongStoresWaitingEditsFirst, folderSongKeepsWaitingEditsWhenTheyCannotBeStored |
| FR-010 | src/gui/ai_new_song_window.cpp `storeChartSong` (writeSongFolder, then attachWorkspace); src/gui/studio_shell.cpp:2119 `tellSongKept` | keptAiSongCanBeOpened (both AI ways, after Cancel and after a failed Save: stored when the question comes, folder named, in the recent songs) |
| FR-011 | ai_new_song_window.cpp `storeChartSong`: same person, model and import call as before | keptAiSongCanBeOpened (same model as a song opened at once); test_mg4146_ai_authorship newSongWindowNamesModel, factoryOpenNamesModel |
| FR-012 | document.cpp:655 and :906, after the other song is shown; `clearJournal` leaves a journal this window did not write | discardSaysTheTruth, anotherWindowsJournalStays |
| FR-013 | src/gui/quick_start_wizard.cpp:301-308 | cancelledNewSongLeavesNoFolder |
| FR-014 | docs/guides/quickstart.md:144 and :477; docs/guides/troubleshooting.md:71 and :217 | read |
| SC-001 | 8 of 8 (before: 0 of 8, 03-red-unchanged.log) | cancelKeepsTheSong |
| SC-002 | 8 of 8 saved exactly; 0 of 8 shown after a failed Save | saveStoresTheSongFirst, failedSaveStopsTheWay |
| SC-003 | 8 of 8 | discardSaysTheTruth |
| SC-004 | every note, both AI ways | keptAiSongCanBeOpened |
| SC-005 | 0 questions on 8 ways | savedSongIsNotAsked |
| SC-006 | one question on each of the 8 ways; both pages name it | cancelKeepsTheSong; docs read |
| US1 scenarios 1, 2 | as FR-003, FR-007 | cancelKeepsTheSong, savedSongIsNotAsked |
| US2 scenarios 1, 2 | as FR-004 | saveStoresTheSongFirst, failedSaveStopsTheWay |
| US3 scenarios 1, 2 | as FR-005 | discardSaysTheTruth, importSaysThatUndoBringsItBack |
| US4 scenario 1 | as FR-010, FR-011 | keptAiSongCanBeOpened |
| US4 scenario 2 | ai_new_song_window.cpp: the reasons before `attachWorkspace` | aiSongThatCannotBeStoredAsksNothing |

## Not covered

- A song text (File > Import, song text) with the question is read, not tested here; it calls the same function as Import MIDI.
- A song folder that opens read-only, or an AI song while a song folder is open, behaves as before; the second is MG-4431.
- Linux and macOS runs: by CI.
- Four tests of the touched areas fail on this branch: test_mg4177_import_roles, test_develop_idea_task_path, test_verb_reply_kept and
  ux.inventory_drift. The first three have their repair on integ/round3-small (4f568a1a03, e16ba99584, 52c08a933b, fd41692173), the
  inventory was regenerated there (0d003ea710).

## Findings

None open. Checked: 14 FR, 6 SC, 8 acceptance scenarios, the plan's decisions, and the constitution's rule that only the document opens a
song folder (governance.architecture). During the check one gap was found and closed: File > New after a saved song asked about an empty
song (T019).
