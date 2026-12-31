# Implementation Plan: A merge names the newer notes that it takes out (MG-4929)

**Branch**: `feat/mg-4929-4931-named-losses` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The search that promotions use since MG-4737 also runs for merges, once in the shared merge action and once in the merge window. Two writers
store on the version that they checked instead of reading the head again.

## Technical Context

**Language/Version**: C++20, Qt Widgets for the window | **Primary Dependencies**: `changed_since_draft` (MG-4737), `runMergeAction`,
`resolveConflicts`, `chartproj::importChart`, `DocumentBridge` | **Storage**: none new | **Testing**: CTest with the planted song of MG-4737
through the MCP call, both command lines and the real window | **Target Platform**: Windows x64 first; no platform code |
**Project Type**: library, command line, MCP, studio | **Performance Goals**: no older version is read when the merge takes no note out |
**Constraints**: mg_core stays free of Qt; answers without newer notes stay byte for byte | **Scale/Scope**: the last 50 versions, as MG-4737

## Constitution Check

- I Platforms: no platform code. PASS.
- II Qt-free core: the search is in mg_core. PASS.
- III Offline and consent: no connection. PASS.
- V Honest verification: every route is tested, with a planted fault. PASS.
- Workspace: stale refusal is kept and made complete. PASS.
- Re-check after design: no violation.

## Project Structure

```text
src/workspace/changed_since_draft.cpp   # newerNotesOfMerge, the words for a merge
src/workspace/merge_action.cpp          # the report of a merge
src/gui/merge_dialog.cpp, src/gui/promotion_notice.cpp
src/workspace/chart_project.cpp, src/gui/ai_verb_panel.cpp, src/cli/studio/studio_script.cpp
```

**Structure Decision**: one search and one place for the words; the routes only print.
