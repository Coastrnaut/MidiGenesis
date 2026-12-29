# Implementation Plan: An unsaved AI answer is tried again at every save and never lost without a question (MG-4399)

**Branch**: `fix/studio-kept-answers` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

1. **What is unsaved.** `ComposerSessionService::unsavedAnswers()` counts the waiting changes of a session that used an AI
   connection and have no stored copy, or whose session record couldn't be written.
2. **Tried again.** `saveUnsavedAnswers()` calls the existing `persist()` once and keeps the status short. The service calls it
   when the document says that the song is saved (`saveStateChanged` with the state Saved), from the event loop, so never inside
   the save that is going on. Its own save's signal is ignored, so a try can't start the next one.
3. **On the right version.** `persist()` stores a change on the version it was made from when the song has moved on. That version
   is kept in `runBase_`, which now follows `docBase_` after an approval too.
4. **Closing.** `MainWindow::closeEvent` calls `mayLoseSessionAnswer()` right after the same check of the AI windows (MG-3939),
   before anything is closed.
5. **During a run.** The hook of MG-4103 (`SessionConfig::keepAnswer`) is set for every run with an AI connection that can't be resumed,
   and the coordinator calls it for roles with tools too. `arrivedUnsaved_` counts what arrived and isn't stored; the close reads it.
   A cancelled run reviews what had arrived before it ends (`Coordinator::finishCancelled`), so it is listed.
   `mayStopSessionRequest()` asks about a paid request under way and closes the window once the run has ended.
6. **Starting.** `mayReplaceRestored()` becomes `mayReplaceSession()`: it tries once more to store, and refuses while an answer is still unsaved in a song
   folder; without a song folder, or read-only, the studio asks first (Go back, Save as..., Discard; MG-4441 builds it).

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets; src/gui, and one condition in src/orchestration/coordinator.cpp.
**Primary Dependencies**: none new.
**Storage**: the song folder, through `ws::saveCandidate` and the session record; a list for the changes after the 64th is added (data-model.md).
**Testing**: tests/gui/test_unsaved_answer_kept.cpp (mg_studio_tests, offscreen): the real window, its composer panel's buttons, a
scripted stand-in model, a second SQLite connection that holds the song file's write lock.
**Target Platform**: Windows, Linux, macOS.
**Performance Goals**: no work at a save when nothing is unsaved (one count).
**Constraints**: a try while the song file is locked waits for the store's time limit (5 s), so a try follows only a successful save,
the close or a start, never a timer.
**Scale/Scope**: at most `ws::kMaxSessionProposals` changes.

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| Offline first, no silent sending | nothing is sent; `persist()` never uses a provider | PASS |
| Studio 2.0 durable workspace | the answer goes through the same candidate store; the song's head never moves; outdated approvals stay refused | PASS |
| Qt-free core | one condition less in the Qt-free coordinator; no Qt there | PASS |
| Honest messages | the status says what is and isn't saved; no text claims a listing that isn't there | PASS |
| Verification | red test first; one planted fault per behaviour | PASS |

Post-design re-check: PASS.

## Project Structure

```text
specs/4399-mg-4399-unsaved-answer-kept/
  spec.md plan.md research.md data-model.md quickstart.md contracts/unsaved-answer.md checklists/ tasks.md
src/gui/composer_session.h/.cpp    unsavedAnswers, saveUnsavedAnswers, persist on the older version, start refused, status text
src/gui/mainwindow.h/.cpp          mayLoseSessionAnswer, one call in closeEvent
tests/gui/test_unsaved_answer_kept.cpp, tests/qt/CMakeLists.txt
docs/guides/ai-composer.md
```

**Structure Decision**: the session service owns the answer, so it also owns the retry; the window owns the question.

## Complexity Tracking

None.
