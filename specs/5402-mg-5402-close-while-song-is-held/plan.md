# Implementation Plan: Closing answers within a few seconds while another program holds the song

**Branch**: `feat/mg-5402-close-held-song` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

## Summary

Every write of the song starts with taking the write lock, and that is the only place where it waits. The writes of a close get one common object, `WriteWait`, that knows how much of the 5 s is left. A store that has been given one waits only that long for the lock, or 0.25 s when less is left; a write is never left out. The window gives the object to each writing step of its close, and renews it after each question and before each Retry save. Outside these steps every write waits as today.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `mg_core` (Qt-free) for the rule and the session recovery; Qt Sql for the song's file; Qt Widgets for the window. No new dependency.

**Storage**: the song's SQLite file. No schema change, no new record.

**Testing**: CTest: `core.mg5402_close_wait` (in-memory store, clock set by the test) and `test_mg5402_close_held_song` (the studio window offscreen, a second connection as the other program). Existing: `test_unsaved_answer_kept`, `core.workspace_shutdown_standalone`, `backlog.mg4399.*`, `backlog.mg2900.*`.

**Target Platform**: Windows x64; Linux and macOS build the same code.

**Constraints**: nothing is lost that is saved today; the order of a close stays; no new shown words; no request to a provider.

## Constitution Check

- `mg_core` stays free of Qt: `WriteWait` uses the standard library only. PASS
- One durable song service, atomic writes, no write left half done: only the wait before a transaction changes. PASS
- No new outbound connection and no new log. Edits that wait beside a question of the close go into the existing file of the kept edits (MG-4370), only earlier than today. PASS
- Existing contracts: `WorkspaceStore::write()` keeps its errors; `ws.store.busy` comes sooner in a close. PASS

## Design decisions

1. **The wait is shared at the lock, not in the steps.** `gracefulShutdown`, the composer session and the AI action windows keep their code and their order. They only meet a store that waits less.
2. **Each step of the close is wrapped, the questions are not.** Work that arrives while a question is open (an answer of a paid request) therefore keeps the usual 5 s (FR-006) without a rule of its own.
3. **A question renews the wait by the window's own "unblocked" event.** Every message box of the close blocks the main window and lets it go again, so one place covers all questions, also later ones. "Retry save" renews it by itself as well, because tests answer that question without a box.
4. **Automatic saves try briefly while the window closes.** The checkpoint timer, the timer of waiting edits and the timer of the view can only run during a close when a question is open. They first ask for the song for 0.25 s then. When another program holds it, the save comes later. It must not run and fail: a failed save shows "not saved" beside the question, and a waiting edit would not be tried again by its timer. For edits the question is asked before a due copy goes to the writer thread, in `pumpStore`, so both ways of storing obey it. Because a put-off save has not failed, MG-4370 would not keep its edits in a file; `keepWaitingEdits` does it. The close calls it once more at its start when the song is held, because the window then stands still and a person may end the program before any question.
5. **A session with nothing to record is read, not written.** `recoverAfterRestart` looks first with a read. The write checks again inside its transaction, as today.
6. **After the lock is taken, the usual waiting time is set again,** so a commit is never hurried.

## Project Structure

### Documentation (this feature)

```text
specs/5402-mg-5402-close-while-song-is-held/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/close-wait.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/write_wait.h    new: WriteWait, withWriteWait
include/midigenesis/workspace/store.h         shareWriteWait, SharedWriteWait; in-memory store
include/midigenesis/workspace/health.h        the guarded store hands it on
src/workspace/store.cpp                       in-memory store waits as told
include/midigenesis/workspace_qt/sqlite_store.h, src/workspace_qt/sqlite_store.cpp
src/orchestration/session_service.cpp         read before write
src/gui/document.h, src/gui/document.cpp      shutdown with a shared wait; brief automatic saves
src/gui/studio_shell.cpp                      the view's timer
src/gui/context_action_dialog.h, .cpp         an unsaved answer at closing
src/gui/mainwindow.h, src/gui/mainwindow.cpp  the close
tests/core_standalone/mg5402_close_wait_check.cpp, tests/workspace_saving.cmake
tests/gui/test_mg5402_close_held_song.cpp, tests/qt/CMakeLists.txt
```

**Structure Decision**: the rule lives in `mg_core`, next to the store; the window only decides when a close starts, asks and ends.

## Complexity Tracking

None.
