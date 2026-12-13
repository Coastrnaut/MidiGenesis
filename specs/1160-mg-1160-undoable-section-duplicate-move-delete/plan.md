# Implementation Plan: Undoable section duplicate, move and delete

**Branch**: `feat/b1000-studio-edit-2` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Delete becomes the fifth operation of the existing section edit: the same pure preview, the same stale check and the same commit as one
undo step. It removes the section's bars, closes the gap and carries the settings the later music relies on. A test proves
exact undo of delete, duplicate and move through the workspace service.

## Technical Context

**Language/Version**: C++20; the edit is Qt-free, the panel is Qt 6 Widgets
**Primary Dependencies**: `arrange::previewSectionEdit`, `TimeMap`, `regionLockViolations`, `ws::DocumentBridge`, `SectionEditPanel`
**Storage**: no format change
**Testing**: `core.section_edit` (extended), `workspace.section_ops_undo` (new), the panel test (extended)
**Target Platform**: Windows x64 of record; Linux and macOS build the same code
**Project Type**: desktop application with a Qt-free core library
**Performance Goals**: as today (preview of 10,000 notes under 1 s in Release)
**Constraints**: results of the four existing operations do not change
**Scale/Scope**: about 200 lines of code and 250 lines of tests

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core: the edit stays in mg_core. One song service: the commit is one `DocumentBridge` edit with the service's own lock and
  revision checks; preview adds refusals, it removes none. Offline: nothing is sent.

No violation to justify.

## Project Structure

```text
include/midigenesis/arrange/section_edit.h, src/arrange/section_edit.cpp   SectionOp::Delete, carried settings, refusals
src/gui/section_edit_panel.cpp                                             "Delete with its bars"
tests/core_standalone/section_edit_check.cpp                               delete rules
tests/core_standalone/section_ops_undo_check.cpp, tests/arrangement.cmake  workspace.section_ops_undo
tests/gui/test_section_edit_panel.cpp                                      delete from the panel
```

**Structure Decision**: one more operation in the existing pure function, so preview, text, stale check and undo are shared.

## Complexity Tracking

None.
