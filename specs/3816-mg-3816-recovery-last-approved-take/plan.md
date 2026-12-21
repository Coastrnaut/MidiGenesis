# Implementation Plan: Recovery shows the last approved take and what changed since (MG-3816)

**Branch**: `feat/g-workspace-4` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free reader finds the newest approved version of the opened branch and compares it with the stored version using the
exact note diff of MG-498. The studio runs it once, only when the recovery question is due, and puts the sentence into the
question and the status line and the note list behind "Show Details...".

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the question (mg_gui)
**Primary Dependencies**: mg_orchestration (`diffNotes`, MG-498), mg_core workspace (`history`, `metadata`, `decisions`,
`diffEnvelopes`); no new dependency
**Storage**: read only
**Testing**: Qt test `tests/gui/test_recovery_approved_take.cpp` (offscreen, real workspaces), its main case registered as
`backlog.cap_0614.ac05_show_last_approved_take_delta_recove`; existing `test_studio_recovery`
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Performance Goals**: a normal open reads nothing more; a recovery reads at most 1000 version records and one version
**Constraints**: the scan of MG-346 and its choices are unchanged
**Scale/Scope**: 2 new core files, document.h/.cpp, the question in mainwindow.cpp, 1 test

## Constitution Check

- II Qt-free core: the reader and its text are plain C++. PASS
- Studio 2.0: no change without the person; recovery stays read-only until a choice is made. PASS
- V Proportionate verification: one test on real workspaces compares with an independent count. PASS
- Offline: no network, nothing is resent. PASS

## Project Structure

```text
include/midigenesis/orchestration/recovery_take.h, src/orchestration/recovery_take.cpp   find, compare, words
src/gui/document.h, src/gui/document.cpp                                                 run once before the question
src/gui/mainwindow.cpp                                                                   question text and details
tests/gui/test_recovery_approved_take.cpp, tests/qt/CMakeLists.txt                       test
```

## Complexity Tracking

None.
