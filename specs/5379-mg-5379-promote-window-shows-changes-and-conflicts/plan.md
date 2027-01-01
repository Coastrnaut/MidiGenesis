# Implementation Plan: Promote candidate shows the changes and conflicts before the choice (MG-5379)

**Branch**: `feat/night-group-2-ways` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

## Summary

The preview of MG-3025 is put into words in the core, and the question how to promote becomes a small window that shows them.

## Technical Context

C++20, Qt Widgets. No new dependency. Tests: one in the core with songs in memory, seven in the real window, offscreen.

## Constitution Check

- Qt-free core: the words are in src/workspace, without Qt. Pass.
- Offline: nothing is sent. Pass.
- The person decides: Cancel is the default; no path stores without a click or Space on a named button. Pass.

Checked again after the design (research.md, data-model.md, contracts): Pass, no violation.

## Decisions

- The words are a function of the core, because its test needs no window and a command may use it later.
- The reason sentences of Merge from branch are made public (`mergeReasonText`), not written a second time.
- The list remembers the version of the branch it was made for. The promotion's preparation names the version it was made on; when
  they differ, the list is made again. No second check of the head is needed.
- The changes start at the last shared version ([research.md](research.md), R1).

## Project Structure

- include/midigenesis/workspace/promotion_words.h, src/workspace/promotion_words.cpp; src/workspace/merge_conflicts.cpp (one function made public);
  `previewWholeDraft` in include/midigenesis/workspace/promotion_view.h and src/workspace/promotion_view.cpp
- src/gui/promote_dialog.h, src/gui/promote_dialog.cpp; `MainWindow::promoteCandidateInteractive` in src/gui/mainwindow.cpp
- tests/core_standalone/promotion_view_check.cpp (mode words), tests/gui/test_mg5379_promote_window.cpp; tests/gui/test_mg5350_changed_branch.cpp presses the new button
- docs/guides/professional.md
