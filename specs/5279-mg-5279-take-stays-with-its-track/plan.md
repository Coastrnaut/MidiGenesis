# Implementation Plan: A take is kept on the track it was played for

**Branch**: `feat/mg-5279-take-stays-with-its-track` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5279-mg-5279-take-stays-with-its-track/spec.md`

## Summary

The recorder notes the track, its name and the song when a recording starts. Keep writes into that track of that song, and otherwise refuses with the reason; the notes stay in the recorder. What is armed no longer matters after the start.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: Qt 6 Widgets, as today; nothing new
**Storage**: none; a take is held in the window (MG-522 FR-012)
**Testing**: CTest, Qt tests offscreen in `mg_studio_tests` with the mock MIDI input
**Target Platform**: Windows x64; the same code on Linux and macOS
**Project Type**: desktop program
**Performance Goals**: none
**Constraints**: the tests of MG-522 pass unchanged
**Scale/Scope**: `src/gui/midi_recorder.{h,cpp}`, one test file, one paragraph in the guide

## Constitution Check

- Offline and consent: pass. No connection.
- Qt-free core: pass. Only the window library changes; `midi::recording::applyTake` stays.
- Locks: pass. `applyTake` and the document check the locks at Keep, as today.
- Durable songs: pass. One Keep stays one step.
- Verification: tests red first; the planted fault as a patch.

After the design: unchanged, no violation to justify.

## The change

1. `start()` notes `takeTrack_`, `takeTrackName_`, `takeTitle_`, `takeSong_` (`StudioDocument::shownSong()`) and `takeFile_` (`path()`).
2. `keep()`:
   - another song: the number of the song shown differs, and it isn't the same project file. Refused, `record.other_song`.
   - the track isn't in the song: refused, `record.no_track`.
   - otherwise `applyTake(c, takeTrack_, notes)`, as today. A locked track is refused there with today's words.
3. `stop()` names the take's track.
4. docs/guides/professional.md says how a recording is kept; it said nothing about recording before.

`shownSong()` keeps its number for an edit and gives an unknown version from the history a number of its own. That is the rule of the spec's edge case.

## Texts a person sees (for the owner)

After today's "The recording was not kept: " in the review window, and alone in the status bar:

1. Track gone: "The track \"<name>\" is no longer in the song. The recording waits: bring the track back with Undo, then keep it."
2. Another song: "This recording was played for \"<title>\", and another song is open now. The recording waits until that song is back."

## Project Structure

### Documentation (this feature)

```text
specs/5279-mg-5279-take-stays-with-its-track/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/midi_recorder.{h,cpp}       the take's track and song
tests/gui/test_midi_recording.cpp   new slots
tests/qt/CMakeLists.txt             named tests
docs/guides/professional.md         how a recording is kept
```

**Structure Decision**: in the recorder, because it alone holds the take.

## Tests

New slots in `test_midi_recording`; the person's steps go through the menu actions and the buttons of the review window:

- `backlog.mg5279.ac01_kept_after_disarm`: arm off while recording, and while the take waits; Keep and Keep quantized; one step; nothing armed.
- `backlog.mg5279.ac01_kept_after_arming_another`: another track armed while the take waits, and while the recording runs; the other track keeps its bytes.
- `backlog.mg5279.ac01_waits_when_gone_or_locked`: gone, then back by Undo; locked, then unlocked; another song, then back by Undo; the texts in the review window.

Planted fault, only as a patch and on the lead's order: Keep writes into today's track (red in the first two).
