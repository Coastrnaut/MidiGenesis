# Implementation Plan: Offer to prepare a stale edit again on the current song

**Branch**: `feat/b1000-workspace-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`prepareReapplication` joins the MG-1623 unit `workspace/stale_edit`. It checks an out-of-date part against the current song
and returns a new scoped proposal on it, or the reason why not. The Develop idea panel shows one more button while that
succeeds. The button stages the new proposal; Accept stays the only way to commit.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the panel
**Primary Dependencies**: `contextFindings`, `placeOnHead` (MG-1238/1239), `semanticFindings` (MG-745),
`edit::makeScopedProposal` (MG-1059)
**Storage**: none new; one ordinary version when the person accepts
**Testing**: `backlog.cap_0228.ac04_disjoint_stale_edit_rebased` (core), added slots in `test_develop_idea_task_path`
**Target Platform**: Windows x64 of record; same code on Linux and macOS
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: the check runs only while a part is out of date, once per song change
**Constraints**: no write path besides `StudioDocument::approve`; existing error codes and formats
**Scale/Scope**: 1 function, 1 button, 1 core check, 2 window cases

## Constitution Check

*GATE: passed before research and again after design.*

- One song workspace service: preparing is pure. Accept calls `StudioDocument::approve` with the fresh version token, so the
  service still checks version and locks.
- Human control: two explicit choices (prepare, accept); nothing is applied automatically.
- Qt-free core, offline, deterministic: yes. Accessibility: the button has a name and takes keyboard focus.

No violation to justify.

## Project Structure

```text
include/midigenesis/workspace/stale_edit.h, src/workspace/stale_edit.cpp   prepareReapplication
src/gui/develop_idea_panel.h/.cpp      button, staged part, version names in the history text
tests/workspace/stale_edit/stale_reapply_check.cpp, tests/workspace/CMakeLists.txt   core check
tests/gui/test_develop_idea_task_path.cpp   window cases
```

**Structure Decision**: `acceptIfDisjoint` is not used because it commits at once; its parts are reused.

## Complexity Tracking

None.
