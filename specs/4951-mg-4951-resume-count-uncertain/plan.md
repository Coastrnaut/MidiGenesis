# Implementation Plan: the resume choice counts what will really continue (MG-4951)

**Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

One function builds the count line from the items' marks. The dialog shows it instead of the number of all items.

## Technical Context

C++20, Qt 6 Widgets; studio only (`src/gui/resume_choice.*`). No storage, no provider, no core change. Test: `test_resume_choice`
(offscreen).

## Constitution Check

- Qt-free core: untouched. PASS.
- No silent resend, nothing sent by the choice: unchanged, and now said truthfully. PASS.
- New words for the person: a default that waits for the owner. PASS with that note. After the design: unchanged.

## Design

1. `QString resumeCountText(const std::vector<ResumeItem>& items)` in src/gui/resume_choice.h and .cpp counts by `markFor`, so the line
   and the legend can't disagree.
2. `ResumeChoiceDialog` shows it in the count label, with word wrap.
3. MG-3940's contract names the new line and points here.

Caller: `ResumeChoiceDialog`, opened by `SessionControlsBar::resume` (src/gui/session_controls_bar.cpp) from the items that
src/gui/studio_shell.cpp reads from the saved session.
