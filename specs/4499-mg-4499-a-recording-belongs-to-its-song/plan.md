# Implementation Plan: A recording belongs to its song

**Branch**: `feat/mg-4499-a-recording-belongs-to-its-song` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4499-mg-4499-a-recording-belongs-to-its-song/spec.md`

## Summary

The document tells when another song is shown (MG-1562), and the recorder ends the arm then. MG-5279 ties the take to its song and track; its tempo map is added. The question of MG-4461 is asked in the one
place that nearly all ways of opening already pass (`askBeforeOtherSong`, MG-4349).

## Technical Context

**Language/Version**: C++20, Qt 6

**Primary Dependencies**: none new

**Storage**: a composed song that has to wait gets a branch in the open song folder; no new format

**Testing**: CTest, Qt Test in `mg_studio_tests` (offscreen) with the mock MIDI input of `tests/gui/test_midi_recording.cpp`; new `tests/gui/test_recording_belongs_to_song.cpp`

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop application

**Performance Goals**: none

**Constraints**: the musical core untouched; nothing is sent

**Scale/Scope**: `src/gui/midi_recorder.{h,cpp}`, `src/gui/document.{h,cpp}`, `src/gui/mainwindow.{h,cpp}`, `src/gui/simple_compose_page.cpp`, the notice of `src/shell/notifications.cpp`, one test file, two guide pages

## Constitution Check

- I, II, III: no new tool, no network, no provider. Pass.
- IV: Keep stays the recorder's one step with its lock check. Pass.
- V: each requirement has a test through the window's own ways and a planted fault. Pass.
- VI, VII: no claim; no notes in a message. Pass.
- Studio 2.0: in a song folder Keep makes one version before the other song's version. Pass.

After the design: no change, no violation.

## Design

**Document.** `askForOtherSong()` calls the window's question whenever one is set; the window decides what there is to ask. Its answer stays
"changes given up" only for an unsaved song without a folder. `load()` calls it in a song folder too, after the file was read; `attachWorkspace()`
is refused before the question when a folder is attached already. `storeBeside()` stores a song on a new branch of the open folder.

**Recorder.** MG-5279 notes song, track and mark of a take; this feature adds the tempo map (`Origin::map`), which places the notes. An edit of the
song shown renews it while recording; nothing does while `otherSongComing()`. The arm notes `shownSong()` when it is set. When that differs, and on `songLoaded` and `projectOpened`: stop a running take, end the arm, say so.

**Window.** `askAboutRecordedTake(Closing or Opening)` is the question of MG-4461. `askBeforeOtherSong()` asks it first; `newSongCommand()` after its question
about the song folder and before the one about the unsaved song; `useComposedSong()` before it places the song. It lies over the open modal window
(start screen, wizard), as the MG-4349 one does.

**Composed song.** When a job ends while the recorder records or holds a take, the song is stored beside the one shown (`keepBeside()`) and kept as in MG-3935, with
its own reason and place. `composeRefusal()` stops a second Compose before anything is asked or sent. Songs that were under way already are kept beside each other (`alsoKept_`); a notice's button names its job.

**Review window.** Unchanged since MG-5279.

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

No data-model.md: only the composed song of FR-008 is stored, as an ordinary branch.

### Source Code (repository root)

```text
src/gui/{midi_recorder,document,mainwindow}.{h,cpp}
src/gui/simple_compose_page.cpp
src/shell/notifications.cpp, include/midigenesis/shell/notifications.h
tests/gui/test_recording_belongs_to_song.cpp   (new)
docs/guides/professional.md, docs/guides/troubleshooting.md
```

**Structure Decision**: the existing studio layout.

## Complexity Tracking

None.
