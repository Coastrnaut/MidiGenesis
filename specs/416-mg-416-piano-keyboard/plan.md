# Implementation Plan: MG-416 Piano keyboard

**Branch**: `worktree-agent-ac7c9ba5d07f9f204` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/pianoroll/keyboard.h`, `src/pianoroll/keyboard.cpp`, Qt-free): pitch classification
(`isBlackKey`), labels with a selectable middle-C convention (`MiddleC::{C3,C4,C5}`, `keyLabel`), the label policy by
row height (`labelPolicy`: <7 px none, 7..11 px C only, >=12 px all), the visible key layout aligned to the roll's
`Viewport` (`keyboardLayout`, rows = `Viewport::yOfPitch(p)` .. +rowHeight, visible rows only), key hit testing
(`keyAtY`), accessible key text (`keyDescription`), and the audition seam: `AuditionOutput` (noteOn/noteOff) plus the
single-voice state machine `KeyAudition` (press/moveTo/release/cancel/setOutput, destructor stops) that guarantees a
matching note-off. `RecordingAudition` (core) records events for tests and is the oracle sink.

Qt (`src/gui/pianoroll_keyboard.h/.cpp`): `PianoKeyboardWidget` paints the layout (white keys full width, black keys
60% width and dark, octave boundary lines, labels inside their rows), shares the roll's viewport via
`LayeredRollWidget::viewportChanged` (new signal, emitted from `setViewport`/resize) and scrolls the roll through
`LayeredRollWidget::setViewport` (wheel, keyboard focus follow). Mouse press/move/release drive `KeyAudition`;
Escape, `focusOutEvent`, `hideEvent`, mouse leaving 0..127 and the destructor call `cancel()`. Keys: Up/Down,
PageUp/PageDown (octave), Home/End, Space press/release (auto-repeat ignored). Accessible name "Piano keyboard",
description of the focused key. The widget is not placed in MainWindow (MG-520 and the Edit workspace wire it).

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), Qt 6 Widgets for the view only.
**Primary Dependencies**: mg_core pianoroll module (Viewport, kMaxPitch).
**Storage**: none (view state only; nothing saved).
**Testing**: `core.pianoroll_keyboard` (Qt-free check: layout alignment at row heights 1..64 x 24 scrolls, labels
anchors, policy thresholds, randomized 6,000-event audition driver with pairing/single-voice/after-cancel invariants,
output swap, unavailable output) + `core.pianoroll_keyboard_oracle` (independent Python oracle recomputes the dumped
128 x 3 labels and colours: 0 mismatches) + `test_layered_roll_keyboard` (offscreen QTest: press/slide/release,
Escape, focus loss, hide, keyboard-only navigation and Space, wheel scroll moves the roll, accessible texts, song
unchanged).
**Target Platform**: Windows x64.
**Performance Goals**: paint cost proportional to visible rows (layout only builds visible rows).
**Constraints**: core Qt-free; no network/file IO; UI thread only paints and handles input.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: keyboard.h/.cpp in mg_core, no Qt |
| V Test-first | Pass: red-phase log before implementation |
| Offline/privacy | Pass: no network, no files |
| Accessibility (keyboard, text alternatives, non-colour cue) | Pass: keyboard path, accessible texts, black keys shorter |
| VI Honest claims | Pass: no audible output or screen-reader session claimed; audition output is a seam until MG-520 |

## Project Structure

```text
include/midigenesis/pianoroll/keyboard.h, src/pianoroll/keyboard.cpp
src/gui/pianoroll_keyboard.h/.cpp, src/gui/pianoroll_raster.h/.cpp (viewportChanged signal)
tests/core_standalone/pianoroll_keyboard_check.cpp, tests/scripts/pianoroll_keyboard_oracle.py, tests/pianoroll.cmake
tests/gui/test_layered_roll_keyboard.cpp
docs/round3/research/piano-keyboard.md, sources S560..S561
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
