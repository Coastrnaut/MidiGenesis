# Implementation Plan: The merge window names the new numbers

**Branch**: `feat/g18-audit-faults-3` (MG-5351) | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

## Summary

One text function beside `changesText` reads the pairs that a prepared merge already has; the window shows its text twice.

## Technical Context

C++20; the text in the workspace library (no Qt), the window in Qt Widgets. No new dependency, no network. Testing: core.workspace_selective_merge_standalone,
test_studio_merge.

## Constitution Check

Principles I to VII: pass (offline; the text is Qt-free; nothing is written differently; tests first; no result is claimed before a log shows it; the text stays in the
window and goes into no log; no new dependency or licence). Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-002, FR-004 | `src/workspace/selective_merge.cpp`, its header | `newNumbersText(staged)`; empty when there are none |
| FR-001, FR-002 | `src/gui/merge_dialog.cpp` (prepare) | adds the sentence |
| FR-003 | `src/gui/document.{h,cpp}` (commitMerge) | gives back the text for the version it stored, after the answers |
| FR-003 | `src/gui/merge_dialog.cpp` (mergeNow) | adds the sentence |
| FR-005 | none | |

## Project Structure

`specs/5351-mg-5351-merge-window-names-new-numbers/` (spec, plan, research, contracts/new-numbers-text.md, quickstart, tasks, checklists); the files above;
`tests/core_standalone/workspace_selective_merge_check.cpp`, `tests/gui/test_studio_merge.cpp`; `docs/guides/professional.md`. No data-model.md: nothing is stored.
