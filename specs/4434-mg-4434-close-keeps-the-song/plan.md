# Implementation Plan: Closing with Save keeps the song you chose to save

**Branch**: `feat/mg-4434-close-keeps-the-song` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4434-mg-4434-close-keeps-the-song/spec.md`

## Summary

The window gets one function that saves an unsaved song: choose the file, compare the song with the one asked about, write. Save, closing, File >
New and MG-4349's question use it. A second small function asks a question again when the song changed while it was open; closing and File > New use it.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: Qt 6 Widgets (studio only)

**Storage**: `.mgproj` files and the recovery journal; no format changes

**Testing**: CTest, Qt Test in `mg_studio_tests` (offscreen); new `tests/gui/test_save_keeps_the_song.cpp`

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop application

**Performance Goals**: none new

**Constraints**: `mg_core` untouched and Qt-free; no request to a provider; the words of MG-1672 and MG-4349 stay

**Scale/Scope**: 2 files in `src/gui`, 1 new test file, 1 guide page

## Constitution Check

- I, II: no new tool, no network, no change to the core. Pass.
- III: no provider call; the job in the tests is an offline Compose job. Pass.
- IV: no music is changed; tests compare whole songs. Pass.
- V: tests go the person's way (window close, menu, button, question, file window); planted faults show that they can fail. Pass.
- VI, VII: no new claim, no song text in a message, no record changed. Pass.
- Studio 2.0: a song folder keeps its own close sequence (MG-345, MG-3934). Pass.

After the design: no change, no violation.

## Design (`src/gui/mainwindow.h`, `mainwindow.cpp`)

- `Status saveSongAskedAbout(const QString& asked)`: `asked` is the `revisionToken()` from before the question or the file window. It takes the song's
  own file or `askSavePath()`, then compares. Errors `save.song_changed` and `save.no_file`, else the result of `saveProjectAs()`. The message is on the status bar.
- `int askAboutShownSong(question, asked)`: notes the token, asks, and asks again while an answer Save or Discard comes back to another token.
  Cancel (and any answer but 0 and 1) is 2.
- `QString notSavedText(error, then)`: "Not saved: ...", a full stop, and what did not happen.
- `saveCommand()`: the part for a song outside a folder is `saveSongAskedAbout(revisionToken())`. The song folder part is unchanged.
- `closeEvent()`: outside a folder `askAboutShownSong(closeDecider_)`, then `saveSongAskedAbout`; on failure the status bar says why and "The studio stays
  open.", and the event is ignored. The save goes through `saveProjectAs`, so the library lists it as after Save.
- `newSongCommand()`: the same two calls; `save.song_changed` gives the new words, all else MG-1672's words. The code stays `new.cancelled`.
- `askBeforeOtherSong()`: its own loop stays (it has the exception for the empty song of File > New); the saving part is the shared function.

## Project Structure

### Documentation (this feature)

```text
specs/4434-mg-4434-close-keeps-the-song/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, converge.md
├── contracts/save-of-an-unsaved-song.md
└── checklists/requirements.md, checklists/no-lost-song.md
```

### Source Code (repository root)

```text
src/gui/mainwindow.{h,cpp}
tests/gui/test_save_keeps_the_song.cpp   tests/qt/CMakeLists.txt (ledger test names)
docs/guides/quickstart.md
```

**Structure Decision**: the existing studio layout; no new library, no new product file.

## Complexity Tracking

None.
