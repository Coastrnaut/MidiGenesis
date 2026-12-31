# Implementation Plan: An answer of an AI action that can't be stored stays in the window

**Branch**: `feat/mg-4448-last-answer-stays-in-the-window` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4448-mg-4448-last-answer-stays-in-the-window/spec.md`

## Summary

The unfinished action of MG-4400 (`UnfinishedAction`, in memory) also carries the answers that arrived and couldn't be stored. The action's window shows them, stores them
on a press, and asks when it is closed. `closeEvent` asks the same for every open action window.

## Technical Context

**Language/Version**: C++20, Qt 6 (the window); the core part is Qt-free

**Primary Dependencies**: none new

**Storage**: the song's present candidate, refused-answer and result records; nothing new on disk

**Testing**: CTest; core check `tests/core_standalone/mg4448_unstored_answer_check.cpp` on the fixture of `mg4400_earlier_answers_check.cpp`; Qt Test
`tests/gui/test_unstored_action_answer.cpp` in `mg_studio_tests` (offscreen). Stand-in model only

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop application

**Performance Goals**: none

**Constraints**: nothing is sent by a retry or a question; the texts sent to the AI don't change

**Scale/Scope**: `contextual_actions.{h,cpp}`, `context_action_dialog.{h,cpp}`, `mainwindow.{h,cpp}`, two test files, one guide page

## Constitution Check

- I: core part without Qt. II, III: no new send, no fallback, no automatic resend. Pass.
- IV: the answer goes through the present checks and waits for approval; locks stay. Pass.
- V: tests on the person's way with a planted fault each. Pass.
- VI, VII: no claim. Studio 2.0: nothing but the song service writes the song. Pass.

After the design: no change, no violation.

## Design

**Core** (`contextual_actions`)

- `UnfinishedAction` gets `std::vector<UnstoredAnswer> unstored`: the answer's JSON, the served model, the refusal when it was refused, the base revision and the task.
  `judge` and `keepRefused` fill it at each place that sets `storeError` today; the loop over `roleResults` adds the ones not reached.
- `create`: with a store error `unfinished` is set in every case, also when nothing was kept. The error code is then `ctx.answer_unstored`; the task stays Running.
  With earlier answers their hand-over goes on as today.
- `Status storeUnstored(UnfinishedAction&)`: stores each waiting answer (candidate or refused answer) and removes it from the list at once, so a
  second failure can't store one twice. While the task is Running it then does `finish`. While the task waits for approval the new
  candidate joins it, and a new result record with the full counts is written (the last one counts, as `list()` reads today). When the earlier ones
  were decided meanwhile, the answer gets a task of its own in the same edit session, with "stored late" and the first action's id.
- `Status discardUnstored(UnfinishedAction&)`: forgets the answers; writes the end "failed" when that is still open and can be written.

**Window** (`ContextActionDialog`)

- A box above the buttons, shown only with an unstored answer: the sentence of contracts/window.md, the text (read-only), "Store the answer", "Copy the answer".
  "Create candidate" and "Preview again" are off meanwhile; `refreshPreview` doesn't switch Create on.
- `bool mayLoseAnswer()`: no unstored answer: true. One `storeUnstored`; done: true, status line. Otherwise the question. `reject()` and `closeEvent` of the dialog use it.

**Studio** (`MainWindow::closeEvent`): for every open `ContextActionDialog`, `mayLoseAnswer()`, after the AI verbs panels and before the composer session.

## Project Structure

### Documentation (this feature)

```text
specs/4448-mg-4448-last-answer-stays-in-the-window/
├── spec.md, plan.md, research.md, quickstart.md, tasks.md
├── contracts/window.md
└── checklists/requirements.md, checklists/unstored-answer.md
```

No data-model.md: no new record; the one struct in memory is described above.

### Source Code (repository root)

```text
include/midigenesis/orchestration/contextual_actions.h, src/orchestration/contextual_actions.cpp
src/gui/context_action_dialog.{h,cpp}, src/gui/mainwindow.cpp
tests/core_standalone/mg4448_unstored_answer_check.cpp, tests/gui/test_unstored_action_answer.cpp   (new)
tests/ai_actions.cmake, tests/qt/CMakeLists.txt, docs/guides/ai-composer.md
```

**Structure Decision**: the existing layout.

## Same place, other ids

- The end of an action: MG-4443 (off the window's thread; first), MG-4273 (text of a refused reply; may use the same box).
- `closeEvent`: MG-4461, MG-4441, MG-4370, MG-4132. One after the other.

## Complexity Tracking

None.
