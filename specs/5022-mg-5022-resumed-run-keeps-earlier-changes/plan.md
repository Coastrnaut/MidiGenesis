# Implementation Plan: A resumed run keeps the earlier changes

**Branch**: `feat/mg-4319-4448-no-answer-lost` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5022-mg-5022-resumed-run-keeps-earlier-changes/spec.md`

## Summary

A resumed run starts with the stored changes of the interrupted run in its own list of kept changes and marks them as carried over. An answer
that gives one of them again takes its place. What is still marked when the run ends early is shown and decided like any other stored change.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: Qt 6 Widgets

**Storage**: the session record in the song; no new field, no migration

**Testing**: CTest, Qt offscreen, scripted model marked as mock | **Target Platform**: Windows, Linux, macOS

**Project Type**: desktop application

**Performance Goals**: none; at most a few dozen entries | **Constraints**: nothing is sent

**Scale/Scope**: two source files with their headers, one test file, one test registration

## Constitution Check

| Principle | Result |
|---|---|
| Qt-free core | One Qt-free addition: `Coordinator::withdrawWaiting`. |
| Offline default, no resend | Nothing is sent or sent again. |
| Durable work | Every save during the resumed run names the earlier changes. |
| Person decides | Each change is offered; none is applied or dropped by itself before the run has replaced it. |

No violation. The check after the design gives the same result.

## Design

All of it in `ComposerSessionService` (src/gui/composer_session.cpp).

- **Start** (`start`): for a resumed run the stored changes come from the record read at opening or, in the same window, from the session itself.
  They fill `runKept_`; their ids go into `carried_`.
- **An answer is stored** (`keepAnswerNow` through `keepInRun`): a carried entry with this id is replaced where it stands and is no longer carried;
  any other change is added at the end. The running status counts only what isn't carried.
- **Every save** (`buildRecord`, unchanged): writes the entries of `runKept_` that the run's own list lacks, so the earlier ones are named.
- **The end** (`finishRefresh`): after a completed run the entries still carried are dropped. After a cancelled, failed or used-up run they stay and
  count in the end text.
- **The list** (`keptOnly`, unchanged): shows them once the run has ended.
- **Decisions**: `decideKept` and `approveRestored` handle them as they do for changes kept since MG-4103. `approveRow` now withdraws the undecided
  ones as `decideKept` did already.
- **The warning about unsaved answers** (`waitingUnstored`): leaves carried entries out, because the song's older record and drafts hold them.

- **Resume** (`resumeRun`): saves changes that are only in memory, then gets the model and asks about an imported song, and only then changes
  anything. `resumeInfo` leaves out runs with the lead composer and runs that wait for a decision.
- **Same id, another change** (`setAsideAnother`): before an answer is stored, each earlier change that only shares its id gets an id of its own.
  All earlier changes are set apart; a new one takes its earlier one's place once it is stored. Offline work does so only with the same music.
- **An earlier change is approved** (`decideKept`): `Coordinator::withdrawWaiting` withdraws what the resumed run still offers.

## Project Structure

```text
specs/5022-mg-5022-resumed-run-keeps-earlier-changes/
  spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md  checklists/

src/gui/composer_session.h
src/gui/composer_session.cpp
tests/gui/test_run_controls_stop_sends.cpp
tests/qt/CMakeLists.txt
```

**Structure Decision**: the test extends MG-4749's file, whose fixture can hold, pause and count requests. There is no contracts folder: no command,
file format or visible wording changes.
