# Implementation Plan: MG-522 MIDI recording

**Branch**: worktree branch (spec dir `522-mg-522-midi-recording`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free take model, `midi::recording`, does four things:

- captures note on/off messages with input timestamps;
- places them on the tempo map;
- produces a quantize preview that never changes its input;
- performs the single, additive, lock-checked `applyTake` mutation.

A GUI `MidiRecorder` adds explicit arm, start and stop on top of the MG-521 `MidiInputService`. It keeps the take pending and commits it with exactly one `StudioDocument::apply` call. In legacy mode that is one undo step. In attached mode it is one workspace version through `DocumentBridge::edit`, and the workspace service checks locks and staleness again.

The `TakeReviewDialog` shows the raw take, the quantize preview (grid and strength) and three actions: Keep, Keep quantized and Discard.

## Technical Context

**Language/Version**: C++20 MSVC `/W4 /WX`; Qt 6 Widgets in the GUI only.

**Dependencies**:
- MG-521: `MidiInputService` gains `clockMs()`, the milliseconds since the device was opened. This is the same clock as the WinMM driver timestamps, which start at `midiInStart`.
- `orch::lockViolations`, the lock authority that the workspace service also uses.

**Storage**: none beyond the song. Only kept notes are persisted, and they go through the existing document path (FR-012). No migration.

**Testing**:
- `tests/core_standalone/midi_recording_check.cpp` (`core.midi_recording_standalone`, runs in every preset) covers:
  - capture and close-at-stop;
  - a note-off for a key held before the take started is ignored;
  - conversion at 120 BPM and over a tempo change (to within 1 tick);
  - the quantize oracle (10/470/1000 at 1/8: 100% gives 0/480/960, 50% gives 5/475/980) and that the input is unchanged;
  - `applyTake` refusals (no track, locked track, empty take, out of range) and that each leaves the composition unchanged;
  - locked notes on the target track stay byte-identical;
  - the order of existing notes is preserved.
- `tests/gui/test_midi_recording.cpp` (RUN_SERIAL; it starts the studio; MOCK input) covers:
  - arm refusals;
  - start refusals (not armed, no input, a take pending, the track was locked after arming);
  - record → stop → pending take with the oracle ticks;
  - the preview does not change the song;
  - Keep adds one undo step, and undo is byte-exact;
  - Keep quantized;
  - Discard;
  - input lost while recording keeps a pending take marked "input lost";
  - attached workspace mode: exactly one version per take and an exact undo;
  - the review dialog has no naming defects;
  - menu actions are present.

**Constraints**:
- `mg_core` stays free of Qt and the OS.
- Recording never writes outside `StudioDocument::apply`.

## Constitution Check

- II (deterministic core): the take model is pure and tested in the core-only preset.
- IV (MIDI correctness): note on with velocity 0 counts as note off (MG-521 decoder), and ticks come from the tempo map.
- V (test-first): there is a red-phase log.
- VI (honest claims): all evidence is MOCK; recording from a real device is owner-pending.
- Studio 2.0: one durable path through the document and the workspace; locks are checked twice (in the core and by the workspace service); the person is the author.

Result: pass.

## Design

- **Arm**: `MidiRecorder::arm(trackId)`. It refuses a missing track (`record.no_track`) and a locked one (`edit.locked`). Transport > "Record arm active track" (`actionRecordArm`, checkable, access key A) arms the piano roll's active track, and unchecking it disarms.
- **Start**: `start()` requires an armed track, a connected input and no pending take, and the armed track must still be unlocked and present. It sets origin = `input->clockMs()` and take start = `startTickProvider()` (the transport position in ticks when the song owns the transport, otherwise 0).
  - Transport > "Record" (`actionRecord`, access key R, Ctrl+Shift+R) toggles start and stop.
- **Capture**: each `messageReceived` feeds the `TakeCapture`. When the state changes to Lost, the take finishes at the last message time and is marked "input lost".
- **Stop**: `finish(input->clockMs())` → `takeToNotes(map, takeStart)` → pending take. An empty take reports "Nothing was recorded". In the studio, stopping opens `TakeReviewDialog`, which is non-modal and has these named controls:
  - `takeReviewDialog`;
  - `takeQuantizeGrid` (1/4, 1/8, 1/16, 1/32; default 1/16);
  - `takeQuantizeStrength` (0..100, default 100);
  - `takePreview` (a read-only text list of raw and quantized starts);
  - `takeKeep`, `takeKeepQuantized`, `takeDiscard`.
- **Keep**: `doc->apply("Record notes" | "Record notes (quantized)", applyTake(track, notes))`. Exactly one step.
- **Status**: the window status bar shows "Recording into <track>", "Take ready: N notes" and similar messages. The focus does not move, apart from showing the review dialog, which is the explicit result of Stop.

## Project Structure

```text
include/midigenesis/midi/recording.h, src/midi/recording.cpp          (new, core)
include/midigenesis/qt/midi_devices.h, src/qt/midi_devices.cpp        (clockMs)
src/gui/midi_recorder.{h,cpp}, src/gui/take_review_dialog.{h,cpp}      (new)
src/gui/mainwindow.{h,cpp}                                             (recorder, actions, accessors)
tests/core_standalone/midi_recording_check.cpp; tests/gui/test_midi_recording.cpp; tests/CMakeLists.txt
docs/round3/ux/keyboard.md (actionRecordArm, actionRecord), capability-map rows, inventory regenerated
docs/round3/research/mg-522-midi-recording.md; S605 new, S601 reused
```
