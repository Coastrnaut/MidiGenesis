# Implementation Plan: A recording belongs to its song

**Branch**: `feat/mg-4499-a-recording-belongs-to-its-song` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4499-mg-4499-a-recording-belongs-to-its-song/spec.md`

## Summary

The document already counts the songs it has shown (`song_`, MG-1562). The recorder keeps that number with the arm and with the take. The question of MG-4461 is asked in the one
place that nearly all ways of opening already pass (`askBeforeOtherSong`, MG-4349).

## Technical Context

**Language/Version**: C++20, Qt 6

**Primary Dependencies**: none new

**Storage**: none

**Testing**: CTest, Qt Test in `mg_studio_tests` (offscreen) with the mock MIDI input of `tests/gui/test_midi_recording.cpp`; new `tests/gui/test_recording_belongs_to_song.cpp`

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop application

**Performance Goals**: none

**Constraints**: core untouched; nothing is sent

**Scale/Scope**: `src/gui/midi_recorder.{h,cpp}`, `src/gui/document.{h,cpp}`, `src/gui/mainwindow.{h,cpp}`, `src/gui/take_review_dialog.cpp`, one test file, one guide page

## Constitution Check

- I, II, III: no new tool, no network, no provider. Pass.
- IV: Keep stays the recorder's one step with its lock check. Pass.
- V: each requirement has a test through the window's own ways and a planted fault. Pass.
- VI, VII: no claim; no notes in a message. Pass.
- Studio 2.0: in a song folder Keep makes one version before the other song's version. Pass.

After the design: no change, no violation.

## Design

**Document.** `int songNumber() const` returns `song_`. `askForOtherSong()` calls the window's question whenever one is set, not only for an unsaved song; the window decides
what there is to ask. Its answer stays "changes given up" only for an unsaved song without a folder. `load()` calls it in a song folder too, after the file was read;
`attachWorkspace()` doesn't when a folder is attached already, because that open is refused.

**Recorder.** `arm()` notes the song number. `start()` notes song number, title, track, track name and tempo map for the take. The `changed` handler does nothing while
`otherSongComing()` is true; otherwise it renews the tempo map of a running take, so a tempo edit counts as today. On `songLoaded` and `projectOpened`, when the
number differs from the arm's: stop a running take (placed by the noted map), end the arm, status text. `keep()` refuses when the take's song number isn't the one shown;
otherwise it writes into the take's track, or into the armed one when that track is gone. `ppq()` and the preview use the noted map.

**Window.** `mayLoseRecordedTake(purpose, parent)` of MG-4461 gets the purpose closing or opening. `askBeforeOtherSong()` calls it first; false returns `doc.open.cancelled` with the text of
[contracts/words.md](contracts/words.md). `newSongCommand()` calls it after its question about the song folder and before the one about the unsaved song; `useComposedSong()`
calls it before it places the song. The question lies over the open modal window (start screen, wizard), as the MG-4349 one does.

**Composed song.** The path for a refused song in `placeComposedSong()` (MG-3935) is also taken when a hub exists and the recorder records or holds a take, with its own
reason. `useComposedSong()` has asked before, so the recorder is free then.

**Review window.** Its first line names the track, and the song when it isn't the one shown; Keep buttons stay on, and the refusal appears there as today.

## Same place, other ids

- MG-4461: the question itself; built first or in the same branch.
- MG-4349 (`askBeforeOtherSong`, `askForOtherSong`), MG-3935 (composed song), MG-4434 (the song file): same functions, no change of their behaviour.
- MG-4500 makes the song folder earlier on the start screen. If it moves the song shown into a folder, that must count as the same song for the recorder.

## Project Structure

### Documentation (this feature)

```text
specs/4499-mg-4499-a-recording-belongs-to-its-song/
├── spec.md, plan.md, research.md, quickstart.md, tasks.md
├── contracts/words.md
└── checklists/requirements.md, checklists/recording.md
```

No data-model.md: nothing is stored.

### Source Code (repository root)

```text
src/gui/{midi_recorder,document,mainwindow}.{h,cpp}
src/gui/take_review_dialog.cpp
tests/gui/test_recording_belongs_to_song.cpp   (new)
docs/guides/professional.md
```

**Structure Decision**: the existing studio layout.

## Complexity Tracking

None.
