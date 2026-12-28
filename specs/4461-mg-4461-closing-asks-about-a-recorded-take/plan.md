# Implementation Plan: Closing asks about a recorded take that was neither kept nor discarded

**Branch**: `feat/mg-4461-closing-asks-about-a-recorded-take` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4461-mg-4461-closing-asks-about-a-recorded-take/spec.md`

## Summary

One more question in the row that `closeEvent` already asks, after those about AI answers and before the song: `mayLoseRecordedTake()`. It uses the recorder's own
`stop`, `keep` and `discard`.

## Technical Context

**Language/Version**: C++20, Qt 6

**Primary Dependencies**: none new

**Storage**: none; a waiting take isn't stored (MG-522 FR-012)

**Testing**: CTest, Qt Test in `mg_studio_tests` (offscreen) with the mock MIDI input of `tests/gui/test_midi_recording.cpp`; new
`tests/gui/test_close_asks_about_a_take.cpp`

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop application

**Performance Goals**: none

**Constraints**: core untouched; nothing is sent

**Scale/Scope**: `src/gui/mainwindow.{h,cpp}`, one test file, one guide page

## Constitution Check

- I, II, III: no new tool, no network, no provider. Pass.
- IV: Keep goes through the recorder's present step, so locks and Undo stay. Pass.
- V: tests close the real window and answer the real question; each has a planted fault. Pass.
- VI, VII: no claim, no notes in a message. Pass.
- Studio 2.0: in a song folder Keep makes one version through the song service, before the close sequence. Pass.

After the design: no change, no violation.

## Design

- `bool MainWindow::mayLoseRecordedTake()` in the manner of `mayLoseSessionAnswer()`: 1. no recorder: true. 2. A running recording: `stop()`; an empty one is not an
  error here. 3. No waiting take: true. 4. The question. 5. Keep: `keep(false, ...)`, which writes into the track of the take (MG-5279); refused: status bar, review window to the front, false. Discard: `discard()`,
  true. Go back: review window to the front, false.
- `closeEvent()` calls it after `mayLoseSessionAnswer()`; false means `ignore()`.
- `stop()` shows the review window through `stateChanged`; the question is modal above it. After Keep or Discard the review window is closed, so that an old take
  isn't shown when the person cancels a later question.

## Project Structure

### Documentation (this feature)

```text
specs/4461-mg-4461-closing-asks-about-a-recorded-take/
├── spec.md, plan.md, research.md, quickstart.md, tasks.md
├── contracts/question.md
└── checklists/requirements.md, checklists/closing.md
```

No data-model.md: nothing is stored.

### Source Code (repository root)

```text
src/gui/mainwindow.{h,cpp}
tests/gui/test_close_asks_about_a_take.cpp   (new)
docs/guides/professional.md
```

**Structure Decision**: the existing studio layout.

## Same place, other ids

`closeEvent`: MG-4441 (paid requests), MG-4370 and MG-4132 (end of the Windows session), MG-4448 (an answer that can't be stored). Built one after the other.

## Complexity Tracking

None.
