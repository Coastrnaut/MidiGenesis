# Implementation Plan: No says what was saved (MG-4931)

**Branch**: `feat/mg-4929-4931-named-losses` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

Both places note whether edits were waiting when they saved. If so, the question gets one sentence, and No and the refusals get other words.

## Technical Context

**Language/Version**: C++20, Qt Widgets | **Primary Dependencies**: `StudioDocument::storePendingEdits` (MG-4132), `SessionControlsBar`,
`CompareDock` | **Storage**: unchanged | **Testing**: CTest with the real window, offscreen, on a planted song |
**Target Platform**: Windows x64 first; no platform code | **Project Type**: studio | **Performance Goals**: none |
**Constraints**: texts without waiting edits stay as they are | **Scale/Scope**: two questions

## Constitution Check

- I Platforms: no platform code. PASS.
- II Qt-free core: only the window changes. PASS.
- III Offline and consent: no connection. PASS.
- V Honest verification: tested in the real window, with a planted fault. PASS.
- Workspace: no edit is lost, no further version is written. PASS.
- Re-check after design: no violation.

## Project Structure

```text
src/gui/promotion_notice.{h,cpp}        # the two sentences
src/gui/session_controls_bar.{h,cpp}, src/gui/studio_shell.cpp   # Run controls
src/gui/compare_dock.cpp                # A/B panel
```

**Structure Decision**: the sentences are in one file; both places use them.
