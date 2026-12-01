# Implementation Plan: MG-525 Playback accessibility

**Branch**: worktree branch (spec dir `525-mg-525-playback-accessibility`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

**`TransportStatusLabel`** (`transportStatus`, in `src/gui/transport_status.{h,cpp}`)
- A permanent widget on the studio status bar.
- It shows a plain-words status of the shared transport: state, bar, beat, total bars, and the active track.
- Its focus policy is `Qt::NoFocus`. Its accessible name is its text and its description is "Transport status".
- A 250 ms timer refreshes the text. When the text changes, a NameChanged accessibility event is sent. Announcements are throttled to one per 1,000 ms while the state is unchanged; a state change is announced immediately.
- The clock is replaceable, and the widget counts its announcements, so tests do not depend on wall time or on an active screen reader.

**`MainWindow` additions**
- Transport menu: "Return to s&tart" (Ctrl+Home, `actionReturnToStart`), "Pre&vious bar" (`[`, `actionPreviousBar`), "N&ext bar" (`]`, `actionNextBar`) and "Announce p&osition" (Ctrl+Shift+Space, `actionAnnouncePosition`). Access keys T, V, E and O are unique in the menu (P, S, A, R, X, N and D are taken).
- `stepBar(delta)` and `returnToStart()`. If the song does not hold the transport yet, it is loaded paused through the same `claimAndLoad` path that Play uses (factored into `loadSongPaused()`). The transport then seeks to the bar start on the loaded song's tempo map, and playing continues if it was playing.

## Technical Context

**Language/Version**: C++20 /W4 /WX; Qt 6 Widgets.

**Testing**: `tests/gui/test_playback_accessibility.cpp` (RUN_SERIAL) covers:
- The bar oracle at 120 BPM in 4/4, where one bar lasts 2 s: `]` twice moves to bar 3, `[` to bar 2, Ctrl+Home to bar 1, and `[` at bar 1 stays at bar 1.
- Playing continues across a bar step.
- A bar step on an unloaded song loads it paused at the target bar, with no sound.
- The status text format, its accessible name and description, and `NoFocus`.
- Focus unchanged after 3 s of mock-clock refreshes while playing, with focus in the track panel, in the piano keyboard strip, and in a line edit.
- Announcement count ≤ seconds + state changes + 1.
- The track name follows the roll.
- Announce position counts exactly one announcement.
- The keyboard map rows (keyboard.md) and that the keys do not conflict.

## Constitution Check

- The core is untouched.
- Human control: commands are explicit and nothing changes the song.
- Evidence: no claims about speech output. Screen-reader listening is owner-pending.

Pass.

## Project Structure

```text
src/gui/transport_status.{h,cpp} (new); src/gui/mainwindow.{h,cpp}
tests/gui/test_playback_accessibility.cpp; tests/CMakeLists.txt (RUN_SERIAL)
docs/round3/ux/keyboard.md (4 rows), capability-map.md, inventory; docs/round3/research/mg-525-playback-accessibility.md (S608, S609)
```
