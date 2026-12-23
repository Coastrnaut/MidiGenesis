# Implementation Plan: Edit apply names a note that a move takes out of the key

**Branch**: `fix/part-edit-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

In `applyOpWithReport` (src/cli/studio/studio_edit.cpp) a note counts as moved when its (tick, pitch) place differs, not
only its pitch; for a `move` op the leading "transposing moves" of the shared warning becomes "moving puts".

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: none new | **Storage**: none | **Testing**: Qt test driving the
in-process studio command line (mg_ws_cli), as MG-2279's test | **Target Platform**: Windows x64 (record) |
**Project Type**: CLI | **Performance Goals**: none | **Constraints**: transpose warnings unchanged; notes written as
asked | **Scale/Scope**: 1 source line set, 1 test file

## Constitution Check

II offline; V one test per AC with the planted pitch-only condition; VI the move is told. PASS before and after design.

## Project Structure

```text
src/cli/studio/studio_edit.cpp                      the condition and the move wording
tests/cli/studio/edit/test_mg4152_moved_note.cpp    the test (backlog id-free: mg4152.moved_note)
tests/cli/CMakeLists.txt                            registration beside MG-2279
```

## Complexity Tracking

None.
