# Implementation Plan: A paid batch can be taken up again

**Branch**: `feat/mg-4852-4850-factory-window` (MG-4850, after MG-4852) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4850-mg-4850-paid-batch-again/spec.md`; research sweep T finding T1 and sweep AA finding AA-4
(read, not reproduced), at 143b9de2cf.

## Summary

Planning also writes `arm.json`. Two functions beside the planner read an earlier batch and list the batches of a folder. The batch window
can open such a folder; it reads its state from the folder and offers Approve, Release, Resume and Rerun song by that state. The runner
is not changed: a start sends only songs with no attempt, as today. The studio shows a hidden batch in the status bar and asks before it
closes on a running one.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: mg_core (`src/orchestration`, `src/ai/factory`, Qt-free); Qt 6 Widgets for `src/gui`

**Storage**: the existing batch folder; new file `arm.json` (schema `mg.factory.arm/1`, which exists)

**Testing**: CTest, Qt offscreen, `tests/gui/test_mg4850_batch_again.cpp`; the counting stand-in route of MG-4852; a set clock for the age

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio plus Qt-free core library

**Performance Goals**: the list reads four small files per batch; it is made when the person opens it

**Constraints**: mg_core stays Qt-free; no send without a press of Release, Resume, Rerun song or the first Approve

**Scale/Scope**: 2 core files, about 8 GUI files (one pair new), 1 new test file

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ only | pass |
| II Local-first, offline core | reading local files; opening makes no connection | pass |
| III Safe optional integrations | the batch goes on only with the AI of its own plan; no fallback, no switch, no resend | pass |
| V Proportionate verification | one test per acceptance point, each with a plant | pass |
| VII Provenance and privacy | the new file holds what the plan already holds; no key, no path of a person's song | pass |
| Studio 2.0 | paid work survives closing and restarting | pass |

Post-design re-check: unchanged, pass.

## Design by FR

- **FR-001**: `armFile(arm)` in `src/orchestration/factory_ask_plan.cpp` turns the pinned description back into the file form. `planAsk`
  checks first that reading it back gives the same label, then writes it with the other files.
- **FR-002**: `earlierAsks(folder)`; `src/gui/factory_batch_list.{h,cpp}`; Tools > Song batches.
- **FR-003, FR-012**: `readAsk(folder)` compares the song list's sha256 and the arm's label with `run.json`, and the plan's sha256 with
  `ask.json`; `runFactory` keeps its own checks at every start.
- **FR-004, FR-006**: `approve()` starts the pilot only in the window that planned the batch; on every opened batch it only records.
- **FR-005**: `resume()` clears both marks through `FactoryRunHold`, then starts, or returns to "waiting for release".
- **FR-007**: `rerunSong()` with `FactoryRunPage::makeRerunQuestion`, the one existing question.
- **FR-008, FR-013**: `src/gui/factory_batch_close.{h,cpp}` holds the numbers and the one question; `FactoryBatchStrip`, two status bar buttons
  owned by `StudioShell`; the window stays alive while its batch is unfinished.
- **FR-009, FR-014**: `MainWindow::mayStopBatch` asks once for the batch window and every running Run page, stops them all and closes when they
  have ended; a second strip follows the Run page, which asks itself only when it is in another window.
- **FR-015**: the existing session-end handler of `MainWindow` pauses the batches first; both windows' ends keep a Pause a Pause.
- **FR-018**: the same handler stores the batch folders in the person's settings; `src/gui/factory_batch_notice.cpp` reads them at the start
  and looks into each folder. It writes no file into a batch folder.
- **FR-016**: `askWaitingBatchClose`; `mayStopBatch` is called last in `closeEvent`, before the song is closed.
- **FR-017**: MG-4833 (`lastStartedAttempt` in the runner); nothing is built here.
- **FR-010**: the window replaces the runner's text for the codes that name a command.
- **FR-011**: `runnerAlive` of the folder's lock.

## Project Structure

### Documentation (this feature)

```text
specs/4850-mg-4850-paid-batch-again/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/batch-window.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/factory_ask_plan.h, src/orchestration/factory_ask_plan.cpp
src/gui/factory_ask_view.h, factory_ask_view.cpp
src/gui/factory_batch_list.h, factory_batch_list.cpp   (new)
src/gui/studio_shell.h, studio_shell.cpp, mainwindow.h, mainwindow.cpp
src/shell/levels.cpp                                  (the new menu entry's level)
tests/gui/test_mg4850_batch_again.cpp                 (new)
tests/gui/test_mg4850_close_batch.cpp                 (new; User Story 4)
src/gui/factory_batch_strip.{h,cpp}, factory_batch_close.{h,cpp}   (new; User Story 4)
src/gui/factory_run_page.{h,cpp}                      (User Story 4)
```

**Structure Decision**: reading a batch lives beside planning it, so both know the same files; the runner stays the only sender.

## Neighbours

- MG-4720 changes how a second start of a folder takes its jobs; the window leaves `jobsGiven` and `capCellsGiven` unset, so the folder's
  own numbers hold.
- MG-4833 changes how guard files are read in the runner; the window reads the approval only to offer buttons, the runner decides.
- MG-4864 owns the other question boxes; the Run page's closing question is here (ruling 319). MG-3909 (X-5) names an accepted model change in the approval.
