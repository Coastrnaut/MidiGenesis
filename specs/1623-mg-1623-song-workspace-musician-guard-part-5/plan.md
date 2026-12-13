# Implementation Plan: Warn when the harmony changed under a prepared part

**Branch**: `feat/b1000-workspace-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1623-mg-1623-song-workspace-musician-guard-part-5/spec.md`

## Summary

A small Qt-free unit in the workspace module (`stale_edit.h/.cpp`) turns the MG-1238 context findings into the harmony
findings of a part's bars and one warning sentence. Three studio windows append that sentence to the refusal they already
show: the Develop idea panel, the composer session (running and restored) and the register planner. The approval inbox adds
it to its out-of-date items and to their refusal. Nothing is committed.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the three windows
**Primary Dependencies**: `workspace/stale_proposal.h` (contextFindings, describeFindings)
**Storage**: none; nothing is written, no format changes
**Testing**: `backlog.cap_0225.ac05_stale_harmony_warning` (core), `test_develop_idea_task_path` and
`test_register_planner_dialog` (added cases)
**Target Platform**: Windows x64 of record; same code on Linux and macOS
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: one comparison of chords and key per bar, only after a refusal
**Constraints**: core Qt-free; `ws.service.stale`, error codes and stored records unchanged
**Scale/Scope**: 1 new unit, 3 windows, 1 core check, 2 extended window tests

## Constitution Check

*GATE: passed before research and again after design.*

- Single song workspace service: the helper is pure and has no service access; commits still go only through
  `StudioDocument::approve` and the workspace service, with their lock and revision checks.
- Human control: the warning commits nothing and offers no way around the refusal.
- Qt-free core, offline, deterministic: yes.
- Accessibility: the text goes into status labels already reachable with Tab.

No violation to justify.

## Project Structure

```text
include/midigenesis/workspace/stale_edit.h   new: changedRange, harmonyFindings, harmonyWarning
src/workspace/stale_edit.cpp                 new
src/gui/develop_idea_panel.cpp               both stale branches of acceptProposal
src/gui/composer_session.h/.cpp              keeps the song the session was prepared on; approveRow, approveRestored
src/gui/register_planner_dialog.cpp          applyProposal
include/midigenesis/orchestration/approval_inbox.h, src/orchestration/approval_inbox.cpp   item text and refused approval
tests/core_standalone/approval_inbox_check.cpp   harmony case
tests/workspace/stale_edit/stale_harmony_check.cpp   new core check
tests/workspace/CMakeLists.txt               registers it
tests/gui/test_develop_idea_task_path.cpp    harmony case
tests/gui/test_register_planner_dialog.cpp   harmony case
```

**Structure Decision**: a separate unit, because `stale_proposal.*` is the core acceptance path; the warning is a reader
of it. MG-1633 adds the re-preparation to the same new unit.

## Complexity Tracking

None.
