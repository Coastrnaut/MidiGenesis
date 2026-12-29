# Implementation Plan: Track commands use the active track of the roll in front

**Branch**: `feat/mg-4479-4635-lock-ref-write-order` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

One question, "which track is active in the roll in front?", answered in one place and asked by the six commands. The
studio shell answers it from the edit tab shown (remembering the roll tab shown last); the main window falls back to the
single-track roll when there is no shell.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (src/gui only; mg_core untouched)
**Testing**: QtTest GUI test, offscreen (tests/gui, picked up by the glob in tests/qt/CMakeLists.txt)
**Target**: midigenesis_studio; Windows primary, Linux/macOS dev
**Constraints**: no new person-visible text; no change with the single-track roll in front (FR-003); no build until the lead
names a slot

## Constitution Check

- Qt-free core: unchanged (only src/gui). PASS
- Offline default, providers, consent: Regenerate and the extension command keep their own consent and proposal path;
  only the track argument changes. PASS
- Locks and transactional edits: the commands keep their lock checks (the recorder refuses a locked track). PASS
- Spec Kit and tests with plants: six plants, one per command. PASS

## Design

1. `StableId StudioShell::frontRollTrack() const` (src/gui/studio_shell.h/.cpp): if the shown tab of `editViews_` is the
   layered roll, `rollEditor_->layers().active()`; if it is the single-track roll, its `track()`; otherwise the roll tab
   shown last, kept in a member updated on `QTabWidget::currentChanged` (initially the layered roll, index 0).
2. `StableId MainWindow::activeTrackInFront() const` (src/gui/mainwindow.h/.cpp): `shell_ ? shell_->frontRollTrack() :
   (roll_ ? roll_->track() : 0)`.
3. The six call sites use it: Merge (:1107), Private parts (:1164), Record arm (:1259), `markSelectionAsHook` (:2758),
   `generateFromExtension` (:3007) and Regenerate selection (:3031, :3034). An id 0 keeps each command's own no-track
   behaviour (FR-004).
4. Kept on the single-track roll (out of scope, spec Edge Cases): the transport status line (:708), key audition (:754,
   MG-4489's), the session view (:800, :802).

## Testing

tests/gui/test_mg4986_front_roll_track.cpp, an offscreen `MainWindow` (studio2 shell) with tracks Lead and Bass, each with
notes in bars 1-2:
- `layeredTabUsesLayeredTrack`: single-track roll on Lead; layered tab in front with Bass made active through the layered
  roll only (Alt+Down in the layered view); each of the six commands checked by its result: Record arm → `recorder_` armed
  track is Bass and the status bar shows "Armed for recording: Bass"; Regenerate selection and the extension command → the proposal's track;
  Mark hook → the hook's track; Private parts and Merge → the dialog's preset track (read through an accessor or the
  dialog found as a child with a zero-time close).
- `singleTabUsesSingleTrack`: the same with the single-track tab in front → Lead for all six.
- `noTrackInFront`: layered roll with no active track → each command's existing no-track result; never Lead.
- `otherTabUsesLastRollTab`: another tab shown after the layered roll → Bass.
Plants (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4986-plant-0N-*.patch): 01 Record arm, 02 Regenerate selection, 03 Mark hook,
04 extension, 05 Private parts, 06 Merge, each putting `roll_->track()` back at that one site.

## Project Structure

```text
specs/4986-mg-4986-layered-roll-active-track/  plan.md research.md data-model.md quickstart.md contracts/front-roll-track.md
src/gui/studio_shell.h/.cpp   frontRollTrack, last roll tab
src/gui/mainwindow.h/.cpp     activeTrackInFront, six call sites
tests/gui/test_mg4986_front_roll_track.cpp
```
