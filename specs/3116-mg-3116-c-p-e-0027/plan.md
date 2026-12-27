# Implementation Plan: MG-3116 Restore a backup, edit one copy: the library list shows each place's counts

**Branch**: `feat/spec-ahead-4` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A journey test over existing behaviour. `midigenesis_ws restore` (MG-349, restore.h:37) copies the backup's store, so
the restored folder holds the same identity. `library rebuild --root A --root B` (src/cli_ws/ws_cli.cpp scanRoot:1275)
stops at each folder holding `workspace.sqlite`, so a song's own `backups/` folder is never sighted as a third place.
`rebuildLibrary` (library_index.h:97) makes the identity ambiguous with `locations` per path (MG-2214), and
`printEntry` (ws_cli.cpp:1302) prints each `copy:` line with that place's versions and branches; the JSON list writes
`locations`. Expected product change: none. If the journey shows a defect, the fix stays inside `printEntry` or the
JSON entries writer (no stored format change, FR-006).

## Technical Context

**Language/Version**: C++20, Qt 6 test harness · **Primary Dependencies**: mg_ws_cli, mg_core workspace, the
workspace_qt SQLite store · **Storage**: temporary song folders · **Testing**: new slots in
tests/workspace_qt/test_ws_cli_library.cpp (mg_qt_tests, already linked to mg_ws_cli in tests/workspace_cli.cmake:6-7)
· **Target Platform**: all · **Project Type**: CLI · **Constraints**: offline, QT_QPA_PLATFORM not needed (no GUI) ·
**Scale/Scope**: about 1 h

## Constitution Check

- Single durable workspace service; edits are atomic validated commits through it (the test's edit is one
  `WorkspaceService::commit`). PASS
- Restore never overwrites the original (MG-349). PASS. Qt-free core untouched. PASS. Post-design: PASS.

## Project Structure

```text
tests/workspace_qt/test_ws_cli_library.cpp   # new slots editedOriginalShowsEachPlacesCounts, editedRestoredShowsEachPlacesCounts
tests/workspace_cli.cmake                    # registers backlog.mg3116.ac01, backlog.mg3116.ac02
```

## Test plan

- Feature regex: `^backlog\.mg3116\.ac0[12]$`
- Regression: `^backlog\.cap_0573\.|^backlog\.cap_0228\.ac07|^backlog\.cap_0232\.`
- Planted `planted-newest-everywhere`: the test rewrites the JSON list's `locations` so every place carries the
  newest copy's counts and runs the same comparison; it must report unequal.

## Splits

None. Studio library view: none needed (no GUI change).

## Complexity Tracking

None.
