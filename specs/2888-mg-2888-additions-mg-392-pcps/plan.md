# Implementation Plan: A set range of bars keeps the chosen notes (MG-2888)

**Branch**: `feat/mg-2888-range-keeps-selection` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

The shared selection says whether a range was chosen or only worked out again. The roll selects a range's notes only when it was chosen.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: shared selection (MG-419, MG-434, MG-435), selection carry (MG-382) | **Storage**: none, view state | **Testing**:
Qt test with real clicks and keys, offscreen | **Target Platform**: Windows x64 first; no platform code | **Project Type**: desktop app | **Performance Goals**: no extra pass
over the song | **Constraints**: no new visible wording; the song's undo history is untouched | **Scale/Scope**: one model class, one listener, four callers

## Constitution Check

- I Platforms: no platform code. PASS.
- II Qt-free core: the model change is without Qt. PASS.
- III Offline and consent: nothing is sent. PASS.
- V Honest verification: planted fault. PASS.
- Workspace: no stored data. PASS.
- Re-check after design: no violation.

## Project Structure

```text
include/midigenesis/timeline/selection.h, src/timeline/selection.cpp   # choose, renew, number of the choice
src/timeline/selection_carry.cpp                                       # a change of branch renews
src/gui/timeline_view.cpp                                              # a rebuild renews, a click chooses
src/gui/task_event_strip.cpp, src/gui/studio_shell.cpp                 # choose
src/gui/pianoroll_edit.cpp, .h                                         # selects notes only for a new choice
tests/gui/test_mg2888_range_keeps_selection.cpp
```

**Structure Decision**: no new product file.
