# MG-3935: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3935-results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/gui/document.cpp:458` (Status StudioDocument::storeSong) stores at once and answers | `tests/gui/test_song_not_replaced.cpp:203` (fiveCommandsWithoutLocks): the version is there when the command returns | met |
| FR-002 | `loadSong` returns before it starts the new song | `tests/gui/test_song_not_replaced.cpp:164` (fiveCommandsOnALockedSong): song, versions, undo, redo, file and import report as before, also 700 ms later; a failed store: `tests/gui/test_song_not_replaced.cpp:309` (failedStoreIsNotImported) | met |
| FR-003 | the locks are named by `brokenLocks` in `storeSong` | `fiveCommandsOnALockedSong`: exact beginning and end of the text for each command; other reasons: `tests/gui/test_song_not_replaced.cpp:289` (readOnlyFolder), `tests/gui/test_song_not_replaced.cpp:249` (waitingEditsAndOtherWriters) | met |
| FR-004 | same | `failedStoreIsNotImported`: the whole text is compared | met |
| FR-005 | each command returns a `Status` | `fiveCommandsOnALockedSong`: not ok for each. Compose ends later, as a job; its answer is `useComposedSong` and the kept song | met |
| FR-006 | `src/gui/mainwindow.cpp:1636` (Status MainWindow::useComposedSong) | `tests/gui/test_song_not_replaced.cpp:341` (composedSongIsKept): kept through a refusal, a failed composition and a dismissed notice, replaced by the next one, used from the notice by keyboard; `tests/gui/test_song_not_replaced.cpp:428` (pageOffersTheKeptSong): from the page by keyboard; `tests/gui/test_song_not_replaced.cpp:463` (classicWindowPromisesNothing) | met |
| FR-007 | the kept song goes through the same step as a composed one | `composedSongIsKept`: refused again while locked; afterwards equal to the composed song on screen and in the folder; no job more | met |
| FR-008 | `src/shell/simple.cpp:113` (void FirstSongFlow::kept), `src/shell/notifications.cpp:191` (Notice composedSongKeptNotice) | `composedSongIsKept`: the notice's title and single count; `pageOffersTheKeptSong`: no export; the only next step is to use the song: `tests/core_standalone/shell_simple_check.cpp:141` (int keptSong) | met |
| FR-009 | a classic song is replaced without the check (MG-3931 FR-006) | `fiveCommandsWithoutLocks`, `tests/gui/test_song_not_replaced.cpp:228` (fiveCommandsOnAClassicSong) | met |
| FR-010 | the texts stand in the labels, notices and status bar that held the texts of success | names of the button in the notice and on the page: `composedSongIsKept`, `pageOffersTheKeptSong` | met |
| SC-001 | as FR-002, FR-003 | `fiveCommandsOnALockedSong` | met |
| SC-002 | as FR-009 | the two tests of FR-009 | met |
| SC-003 | as FR-004 | `failedStoreIsNotImported` | met |
| SC-004 | as FR-007 | `composedSongIsKept` | met |
| SC-005 | none, it is about the tests | planted fault 3935 in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3935-results.md | met |
| AC-1 | as FR-002, FR-003 | `fiveCommandsOnALockedSong`, with the studio's delay | met |
| AC-2 | as FR-009 | same tests as FR-009 | met |
| AC-3 | as FR-004 | `failedStoreIsNotImported` | met |
| AC-4 | as FR-007 | `composedSongIsKept` | met |
| AC-5 | as FR-005 | `fiveCommandsOnALockedSong` | met |
