# Implementation Plan: The merge window shows and approves each finding (MG-4773)

**Branch**: `feat/mg-4772-4773-made-from` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The window works out the song that the current answers would store, lists its findings with a box each, and gives the ticked findings to
the document. The document works out the findings of the song it is about to store and approves only when every one is among those, with the
same key and the same sentence.

## Technical Context

**Language/Version**: C++20, Qt Widgets | **Primary Dependencies**: `semanticFindings`, `semanticFindingText`, `resolveConflicts`,
`MergeCommitOptions::acceptSemantic` (MG-745, MG-2663) | **Storage**: none new | **Testing**: Qt Test, offscreen, on the real window and a
song folder in a temporary directory | **Target Platform**: Windows x64 first; no platform code | **Project Type**: desktop studio |
**Performance Goals**: the list is worked out once per Prepare and once per changed answer | **Constraints**: nothing in mg_core changes |
**Scale/Scope**: one window

## Constitution Check

- I Platforms: Qt Widgets only. PASS.
- II Qt-free core: the rule stays in mg_core; the window only shows it. PASS.
- III Offline and consent: no connection. PASS.
- V Honest verification: tests press the real window's paths; the planted fault is today's call. PASS.
- Workspace: one commit path, unchanged; the person's explicit approval as on the command line. PASS.
- Re-check after design: no violation.

## Project Structure

```text
src/gui/merge_dialog.{h,cpp}   # the list, its label, the check before merging
src/gui/document.{h,cpp}       # commitMerge(..., approvedFindings)
tests/gui/test_mg4773_merge_findings.cpp
```

**Structure Decision**: the document compares keys and sentences itself, so an approval can never cover a finding that the person did not see.
