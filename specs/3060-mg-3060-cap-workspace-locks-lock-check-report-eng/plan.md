# Implementation Plan: Lock check report flags a channel-only change (MG-3060)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two edits in src/orchestration/lock_check.cpp (mg_core, Qt-free):

1. `trackPart` (~280): when a locked track keeps its notes but its settings differ, keep the existing words
   "(its settings would change)" and append ": " plus the changed settings in the fixed order of FR-002, e.g.
   "track 'Bass' is locked (its settings would change): channel 2 to 3". The existing MG-3558 test matches the words up to the
   closing parenthesis (tests/core_standalone/locks_before_saving_check.cpp:126, substring match), so it keeps passing and the
   MG-3558 contract table stays true. A locked track that is gone or has changed bars is reported as now. A new helper
   `settingChanges(const Track& was, const Track& now)` returns the list; it is declared in
   include/midigenesis/orchestration/lock_check.h so tests and other reports can use it.
   Channel-only is already refused: `lockViolations` compares the whole track (`Track::operator==` covers `channel`); the
   feature adds the name, and the test proves the refusal stays.
2. `enteringChanges` (~216): after the controller comparison, add "channel" to the names when `was.channel != now->channel`
   for a track that sounds in the lock's bars, under the same `kRegionControls` gate. `trackHeardOtherwise` (~443, merge) and
   `heardOtherwiseKeys` use `enteringChanges`, so they include the channel without their own change (FR-004).

Lock checks are only asked on new changes; stored projects replay unchanged.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `checkLocksBeforeSaving`, `checkHeardAsBefore`, `trackHeardOtherwise` (orchestration/lock_check.h); `lockViolations` (orchestration/state.h); `Track` (core/score.h)

**Storage**: none

**Testing**: CTest; new program `channel_lock_check` (tests/core_standalone/channel_lock_check.cpp) registered in tests/cli/CMakeLists.txt beside `locks_before_saving_check` (~826); reruns of `cli.locks_before_saving_function`, `cli.locks_before_saving_commands` and `core.locked_bars_workspace`

**Target Platform**: Windows x64 record; Linux and macOS build

**Project Type**: mg_core library

**Performance Goals**: one integer comparison per track per lock

**Constraints**: Qt-free; refusal codes unchanged; existing texts kept as prefixes

**Scale/Scope**: one source file, one header line, one test program

## Constitution Check

- I/II: mg_core, no Qt, deterministic. PASS.
- Locks (Studio 2.0): refusal on locks keeps its single path and code; it gains a reason, never loses one. PASS.
- V/VI: planted channel-blind check and planted false setting name rejected. PASS.

Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/orchestration/lock_check.h    # settingChanges declaration
src/orchestration/lock_check.cpp                  # trackPart detail, channel in enteringChanges
tests/core_standalone/channel_lock_check.cpp
tests/cli/CMakeLists.txt                          # backlog.mg_3060.* registration
```

## Splits

None.

## Complexity Tracking

None.
