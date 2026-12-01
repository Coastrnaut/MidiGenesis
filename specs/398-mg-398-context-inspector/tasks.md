# Tasks: MG-398 Context inspector

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/inspector-contract.md, quickstart.md
**Tests**: required (constitution V). Red phase recorded in `.autonomy/evidence/MG-398/`.

## Phase 1: Setup

- [X] T001 Register `shell_inspector_check` (core.shell_inspector) and mark `test_context_inspector` RUN_SERIAL in tests/shell.cmake

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/core_standalone/shell_inspector_check.cpp: contract table (kinds, precedence Notes > Range > Track, titles, rows), 300 random selections over random songs vs an independent oracle (counts, pitch and velocity ranges, locked and missing counts), lock lines incl. region locks, every edit kind (velocity 1..127, transpose -24..+24 with result 0..127, lock/unlock notes, rename (MG-438 rules), instrument 0..127, lock/unlock track) applied, and refused with the song byte-identical on locked notes, locked tracks, region locks, missing IDs and out-of-range values
- [X] T003 [P] Update tests/core_standalone/shell_layout_check.cpp for the 22-panel catalog (dockInspector right, shell-only, in Professional Edit and Arrange)
- [X] T004 [P] Write tests/gui/test_context_inspector.cpp: studio2 window on a real temporary workspace; notes selected through the shell's SharedSelection (as the roll does) and a range (as the timeline does) appear in the inspector with no further action; each of 6 edit kinds = exactly one stored version (independent read-only open); locked cases = zero versions and the reason names the lock; undo reverts; read-only second window disables edits with the reason; spoken names on all controls; no inspector dock in the classic window
- [X] T005 Build and record the red phase in .autonomy/evidence/MG-398/red-phase-build.log

## Phase 3: User Story 1 - See selection and locks (P1)

- [X] T006 [US1] Declare InspectorSelection, InspectKind, InspectorRow, Inspection, inspect() in include/midigenesis/shell/inspector.h
- [X] T007 [US1] Implement inspect() per contracts/inspector-contract.md in src/shell/inspector.cpp
- [X] T008 [US1] ContextInspectorPanel (title, property table `inspectorProperties`, lock lines) in src/gui/context_inspector.{h,cpp}; refresh on SharedSelection listener and document changed
- [X] T009 [US1] Dock `dockInspector` in StudioShell, catalog entry and Professional Edit/Arrange layouts in src/shell/layout.cpp and src/gui/studio_shell.cpp; View > Panels > Inspector (`actionShowInspector`)

## Phase 4: User Story 2 - Edits through the workspace (P1)

- [X] T010 [US2] InspectorEdit, applyInspectorEdit, inspectorEditLabel in include/midigenesis/shell/inspector.h and src/shell/inspector.cpp ("velocity 1..127", "transpose -24..+24", "program 0..127", track name per MG-438)
- [X] T011 [US2] Edit controls with explicit Apply (velocity, transpose, lock/unlock notes, name, instrument, lock/unlock track) routed through StudioDocument::apply; refusal reason label; read-only disables in src/gui/context_inspector.cpp

## Phase 5: User Story 3 - Follows the song (P2)

- [X] T012 [US3] Missing-note count and refresh after undo/redo/approval in src/shell/inspector.cpp and src/gui/context_inspector.cpp

## Phase 6: Polish

- [X] T013 [P] Research note docs/round3/research/context-inspector.md; source S722 in sources.json, source-register.md, research-review.md
- [X] T014 [P] keyboard.md (actionShowInspector row), capability-map.md, UX inventory regeneration
- [X] T015 Release build, targeted ctest (core.shell_inspector, core.shell_layout, test_context_inspector, plan regressions), Qt-free core build and checks; logs in .autonomy/evidence/MG-398/
- [X] T016 Evidence README and scoped commit

## Dependencies

T001 -> (T002, T003, T004) -> T005 -> US1 -> US2 -> US3 -> Polish.

## Parallel examples

T002, T003, T004; T013, T014.

## Implementation strategy

MVP = US1 + US2 (acceptance: shared selection; edits through the workspace).
