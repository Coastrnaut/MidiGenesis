# Research (read in the code at 3ba5aa31c5; nothing run)

- **Decision: a new small file, not the file of kept edits.** Kept edits hold a whole song and are offered as a new version. A recording is notes that belong to a track and need Keep. Two kinds in one format would mix two questions. The way of writing is the same (`src/workspace/kept_edits.cpp`): one file each, a check sum, `writeTextAtomic(..., false)` so that no safety copy stays behind.
- **Decision: written at `stop()`.** It is the only place where `pending_` gets notes (`src/gui/midi_recorder.cpp:182-201`), and the window hears of it only through `stateChanged()`.
- **Power cut.** `writeTextAtomic` flushes the file before it gets its name; on macOS with `F_FULLFSYNC`, which waits for the drive (`src/platform/platform_posix.cpp`, MG-3838). This is what costs time in SC-004; to be measured first.
- **End of the session.** `commitDataRequest` in `src/gui/mainwindow.cpp` stops batches and shuts the document down. It never looks at the recorder. On macOS the system asks the windows to close, so MG-4461's question comes; not tried.
- **Running windows.** `NamedProcessLock` (`core/platform.h:405`) is freed when the process ends, on all three systems. Alternatives: a process number in the file (numbers are used again), a time (says nothing about life).
- **Recognising the song.** A folder has a workspace number in every version. A single file has none, so its place counts. `shownSong()` counts within one session only and can't be stored.
- **Recognising the track.** Within a session MG-5279 uses a mark that isn't stored. Across sessions: number, name and a check number of the notes.
- **Tempo.** MG-4499 keeps the tempo map of the take (`Origin::map`). The notes are stored as beats already placed with it; the map is needed for the grid and the numbers in the review.
- **The recovery file isn't safe enough.** `RecoveryJournal::append` writes without the flush that waits for the disk, and another running studio can delete the file (MG-5305). So the autosaved state doesn't end the copy.
- **A restored song has no place.** `loadSong` clears the path, so a random mark is noted that also stands in the recovery file. Its name isn't enough: MG-4496 gives each running window its own, but the names are used again in each session.
- **Not looked for:** whether something copies the whole data folder, a support package for example. T002.
- **Only this account.** `writeTextAtomic` makes files with the usual rights of the account on macOS and Linux, so others could read them there if the folder is open to them. The folder's rights have to be set when it is made.
- **Tests that say "nothing is stored".** MG-522's and MG-4461's specs say it (FR-012; Clarifications). Whether a test checks it has to be looked up before the first change (T001).
