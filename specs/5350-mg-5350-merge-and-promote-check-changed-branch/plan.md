# Implementation Plan: Merge from branch and Promote candidate say when the branch changed

**Branch**: `feat/mg-5350-promote-says-main-changed` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

## Summary

Before each of the two commands stores, the version that the window shows is compared with the version that the merge was prepared on. Differences are named with the words of MG-5308
(`ws::changedPlaces`) and asked. When the store finds a still newer version, the merge is prepared again and the newer change is asked.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: MG-5308 (`ws::changedPlaces`), MG-385 (merge window), MG-388 (Promote candidate)

**Storage**: the song workspace; no new record and no new format

**Testing**: Qt tests in the real window, offscreen, with a second writer on the same song

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: desktop program

**Performance Goals**: one read of the branch head at the press; the comparison runs only when the version differs

**Constraints**: nothing new in `mg_core`; no network

**Scale/Scope**: two commands, one new small source file

## Constitution Check

- Qt stays out of the core: the comparison exists in `src/workspace`, the words and questions are in `src/gui`. Pass.
- One song service, no save of a stale version: the store still goes through `commitMerge` and `commitPromotion` with the token of the prepared version. Pass.
- No hidden sending, no attribution lines, no recorded output changed. Pass.
- After the design: the same.

## Project Structure

```text
src/gui/changed_branch.h/.cpp      new: the changed places since the version seen, the first 12, the sentence
src/gui/merge_dialog.h/.cpp        the question at Merge, prepare again
src/gui/mainwindow.cpp             Promote candidate: the places in its question, again after a newer change
src/gui/document.h/.cpp            activeBranchIsAt(version): is this still the stored head of the active branch?
src/gui/session_controls_bar.cpp   its list of 12 comes from changed_branch
tests/gui/test_mg5350_changed_branch.cpp, tests/qt/CMakeLists.txt
tests/gui/test_safe_questions.cpp  a row for the new question box
docs/guides/professional.md        one sentence at each command
```

## Order

Tests first (committed before the code), then the code, then the guide.

## Complexity Tracking

None.
