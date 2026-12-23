# Implementation Plan: Roll edits in a classic song are refused inside a region lock, with the lock named

**Branch**: `feat/r7-g115-studio-window` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3928-mg-3928-roll-region-lock-classic/spec.md`

## Summary

The layered roll's edit step `roll::applyEdit` (Qt-free, src/pianoroll/edit.cpp) applies a validated note edit. It now makes
the edit on a copy and refuses it with `pianoroll.region_locked` when MG-443's `regionLockViolations(before, after)` is not
empty, naming the locks with `describeLockViolations`; the song is untouched. Every roll edit reaches this step
(LayeredRollEditor::submit applies through `StudioDocument::apply` with `roll::applyEdit`; the command line's studio edit
calls it directly), so classic songs get the rule the workspace service already applied to song folders. The command line
maps the new code to its existing `ws.service.locked`.

## Technical Context

**Language/Version**: C++20 (MSVC 2022), Qt 6.11 for the studio tests only

**Primary Dependencies**: mg_core (region_locks, pianoroll); the studio (Qt Widgets) for the tests

**Storage**: classic .mgproj files and song folders (unchanged formats)

**Testing**: Qt Test (mg_studio_tests, offscreen, timeout); CTest registration backlog.mg_3928.*

**Target Platform**: Windows x64 (runs of record), Linux and macOS development

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: one extra copy of the song per committed roll edit (the document already copies it once); no change
to drag previews

**Constraints**: mg_core stays Qt-free; no menu, shortcut or file-format change; stored projects replay unchanged

**Scale/Scope**: one core function, one command-line error mapping, one test file with three registered checks

## Constitution Check

- Principle I (platforms): no platform code; Windows outputs unchanged. Pass.
- Qt-free core: the change is in src/pianoroll (mg_core) and uses only core region-lock functions. Pass.
- Locks and approvals (track/chord/note locks, transactional changes): strengthened; a refused edit changes nothing. Pass.
- Tests with planted faults: AC-3 planted variant. Pass.
- No provider calls, no spend, no new metrics. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/3928-mg-3928-roll-region-lock-classic/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── refusal.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/pianoroll/edit.cpp              # applyEdit: copy, apply, region-lock check, commit
include/midigenesis/pianoroll/edit.h  # error list gains pianoroll.region_locked
src/cli/studio/studio_edit.cpp      # mapRollError: pianoroll.region_locked -> ws.service.locked
tests/gui/test_roll_region_lock.cpp # classic and song-folder matrices, planted sink
tests/qt/CMakeLists.txt             # backlog.mg_3928.ac01, ac02, ac03_planted
```

**Structure Decision**: single project; the rule sits in the core edit step every roll path shares.

## Complexity Tracking

None.
