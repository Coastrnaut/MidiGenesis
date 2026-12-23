# Implementation Plan: Another song asks first when the song in the window is unsaved

**Branch**: `fix/mg-4349-other-song-asks` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4349-mg-4349-another-song-asks-first/spec.md`

## Summary

`StudioDocument::load` and `StudioDocument::attachWorkspace` are the only two functions that end the Undo history of an unsaved
song. Both ask through one hook before they change anything; the window sets the hook to its Save / Discard / Cancel question.
No caller has to remember it. The one way that keeps Undo and did not ask (a library entry from a bundle) calls the same
question. A new AI song is written into its own folder first, by a function that does not touch the document, and is then opened
like any other folder.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (studio only); the workspace library as it is

**Storage**: `.mgproj` files, song folders (`workspace.sqlite`), the recovery journal; no format changes

**Testing**: CTest, Qt Test in `mg_studio_tests` (offscreen); new `tests/gui/test_other_song_asks.cpp`

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop application

**Performance Goals**: none new; a song without unsaved changes opens with one more comparison

**Constraints**: `mg_core` untouched and Qt-free; no request to a provider; merges with MG-4049 (the start screen's folder way)

**Scale/Scope**: 6 files in `src/gui`, 1 new test file, 2 guide pages

## Constitution Check

- I, II: no new tool, no network, no change to the core. Pass.
- III: no provider call. The AI ways are tested with mocks. Pass.
- IV: no music is changed; tests compare whole songs. Pass.
- V: tests go the person's way through the window; planted faults show that they can fail. Pass.
- VI, VII: the author and model of an AI song stay as recorded today (FR-011). The question holds no song text. Pass.
- Studio 2.0 (validated output persisted before display): improved, the AI song is on disk before anything is asked. Pass.

After the design: no change, no violation.

## Design

### The door (`src/gui/document.h`, `document.cpp`)

- `using OtherSongQuestion = std::function<Status()>` and `setOtherSongQuestion(...)`. Ok means go on.
- Private `Result<bool> askForOtherSong()`: false at once when a folder is attached, nothing is unsaved or no question is set;
  otherwise asks. Both users end the Undo history, so the window answers with the words "without Undo". The value says whether unsaved changes were given up.
- `load`: read the file first (an unreadable file asks nothing), then the attached branch, then the door, then today's code; at the
  end `clearJournal()` when changes were given up.
- `load` in a song folder: `return loadSong(...)`. It stores the waiting edits first and never lets the new song wait
  (MG-3935). Today's `commitEdit` puts the project into the queue behind them.
- `attachWorkspace`: the door, then `attachImpl` unchanged, then `clearJournal()` when it opened and changes were given up. With no
  question set (a document without a window) everything is as today, the journal included.

- Static `writeSongFolder(dir, title, write)`: opens the folder with `ws::openWorkspaceDirectory` (lock and store), makes the workspace, calls
  `write(service)` and closes. It is in the document because only the document may open workspaces in the studio (architecture rule
  `workspace-open-hosts-only`).

### The question (`src/gui/mainwindow.h`, `mainwindow.cpp`)

- `askBeforeOtherSong(title, undoBringsItBack)`: today's box with true words, in a loop: when `revisionToken()` differs from the one
  before the box, ask again. Save chooses the file first (the song's own, or the file dialog); a token that changed meanwhile stops
  the way before anything is written, else `saveProjectAs()` writes the song.
  Errors: `doc.open.cancelled`, `doc.open.not_saved`; the message is a whole sentence for the person and is also on the status bar.
- The empty song that File > New puts in place of a saved song is not asked about: `newSongCommand` keeps its token in
  `untouchedNewSong_`, and any later change gives another token. After Discard in File > New the token is not kept.
- `askAboutUnsavedSong(title)` (Import MIDI, song texts) calls it and keeps its code `import.cancelled` and its words.
- `openLibraryEntry` calls it with `undoBringsItBack = true` for a bundle. `openProject` shows the message of a kept song as it is.

### The callers

- `start_screen.cpp`: a cancelled open shows the message without "could not be opened". The open calls themselves stay as they are, so
  MG-4049's one-line change there merges.
- `quick_start_wizard.cpp`: does not make the folder itself any more (`attachWorkspace` does, after the door); `ws.lock.dir` keeps
  today's words; a kept song says so and keeps the draft.
- `ai_new_song_window.*`: `storeChartSong` writes the song with `StudioDocument::writeSongFolder` and then opens with `attachWorkspace`. It returns
  `StoredSong{folder, notOpened}`; `notOpened` is the reason when the song is stored but the window kept its own. New signal
  `songKept(folder, text)`; the window closes, because the reply is a complete song on disk.
- `studio_shell.*`: for a kept song: recent songs, status bar and one notice; also for Open in the view for several songs.

## Project Structure

### Documentation (this feature)

```text
specs/4349-mg-4349-another-song-asks-first/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, converge.md
├── contracts/other-song-question.md
└── checklists/requirements.md, checklists/no-lost-song.md
```

### Source Code (repository root)

```text
src/gui/document.{h,cpp}  mainwindow.{h,cpp}  start_screen.cpp  quick_start_wizard.cpp
src/gui/ai_new_song_window.{h,cpp}  studio_shell.{h,cpp}
tests/gui/test_other_song_asks.cpp   tests/qt/CMakeLists.txt (ledger test names)
docs/guides/quickstart.md   docs/guides/troubleshooting.md
```

**Structure Decision**: the existing studio layout; no new library, no new product file.

## Complexity Tracking

None.
