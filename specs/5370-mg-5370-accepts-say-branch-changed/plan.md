# Implementation Plan: Accept the candidate and Accept part say when the branch changed

**Branch**: `feat/mg-5370-accepts-say-branch-changed` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

## Summary

Both ways already work out the exact result on the stored branch (`orch::previewSelection`) and store only that result on that version. New is the comparison with the version the studio shows, through the
functions of MG-5350, and a second round when the store finds a newer version. A part whose preview is out of date gets a new preview.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: MG-5350 (`changedSince`, `changedBranchText`, `shownVersion`, `preparedVersion`), MG-508 (preview and acceptance of a part), MG-1382 (accept side B)

**Storage**: the song workspace; no new record and no new format

**Testing**: Qt tests in the real window, offscreen, with a second writer on the same song and the real question box

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: desktop program

**Performance Goals**: at most one more preview at the press; the comparison runs only when the version differs

**Constraints**: nothing new in `mg_core`; no network; the question may let the window go away, so nothing of it is used afterwards without a look

**Scale/Scope**: two source files, no new one

## Constitution Check

- Qt stays out of the core: only `src/gui` changes. Pass.
- One song service, no save of a stale version: the store still goes through `orch::acceptSelection` with the token of the preview. Pass.
- No hidden sending, no attribution lines, no recorded output changed. Pass.
- After the design: the same.

## Project Structure

```text
src/gui/compare_dock.h/.cpp              acceptOpened asks about the change and again after a newer one; askAccept: the question box, now also for the decisions window
src/gui/candidate_decisions_panel.h/.cpp acceptPreviewed: preview again, the question, the text after a No
docs/guides/professional.md              one sentence at Promote a candidate
tests/gui/test_mg5370_accepts_changed_branch.cpp   new
tests/gui/test_safe_questions.cpp        the row of the box names its test
tests/qt/CMakeLists.txt                  registration
```

The hosts (`mainwindow.cpp`, `studio_shell.cpp`) don't change: `workspaceChanged` already makes the studio show the stored song. It is now also sent after a No to a changed branch.

## Order

Tests with their registration first, then the compare window, then the decisions window, then the guide.

## Complexity Tracking

None.
