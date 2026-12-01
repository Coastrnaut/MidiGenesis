# Tasks: MG-401 Command palette

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/palette-contract.md, quickstart.md
**Tests**: required (constitution V; keyboard tests are part of the acceptance). Red phase in `.autonomy/evidence/MG-401/`.

## Phase 1: Setup

- [X] T001 Register `shell_palette_check` (core.shell_palette) and mark `test_command_palette` RUN_SERIAL in tests/shell.cmake

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/core_standalone/shell_palette_check.cpp (ranking table per contracts/palette-contract.md, alias table "at least 30 terms" keyed to known ids, 20 music-term queries in the top 3, available before unavailable, empty query order, no match)
- [X] T003 [P] Write tests/gui/test_command_palette.cpp (both shells; Ctrl+K opens with focus in the query; all window commands listed; availability equals action state over no song / song / undo available / read-only; keyboard-only run triggers exactly once; Enter on unavailable triggers nothing and shows the reason; Escape runs nothing and restores focus; self not listed; spoken names)
- [X] T004 Build and record the red phase in .autonomy/evidence/MG-401/red-phase-build.log

## Phase 3: User Story 1 - Find and run (P1)

- [X] T005 [US1] PaletteEntry, searchPalette, paletteAliases in include/midigenesis/shell/palette.h and src/shell/palette.cpp
- [X] T006 [US1] CommandPalette popup and entriesFor(MainWindow&) in src/gui/command_palette.{h,cpp}; actionCommandPalette (Tools, Ctrl+K) in src/gui/mainwindow.cpp

## Phase 4: User Story 2 - Unavailable never executable (P1)

- [X] T007 [US2] Availability and reasons (action enabled/visible, undo/redo, dispatcher isEnabled in studio2) and refusal on run in src/gui/command_palette.cpp

## Phase 5: User Story 3 - Learn the shortcut (P2)

- [X] T008 [US3] Keyboard path per row from KeyActionMap::keyboardPath in src/gui/command_palette.cpp

## Phase 6: Polish

- [X] T009 [P] Research note docs/round3/research/command-palette.md; source S725 in the source register and research review
- [X] T010 [P] keyboard.md row for actionCommandPalette, capability-map.md rows, UX inventory regeneration
- [X] T011 Release build, targeted ctest (incl. test_keyboard_action_map, test_focus_traversal, test_accessible_naming), Qt-free core build; logs in .autonomy/evidence/MG-401/
- [X] T012 Evidence README and scoped commit

## Dependencies

T001 -> (T002, T003) -> T004 -> US1 -> US2 -> US3 -> Polish.

## Implementation strategy

MVP = US1 + US2.

## Phase 7: Convergence

- [X] T013 Move the selection with plain Home/End when the query is empty (Ctrl+Home/Ctrl+End always) in src/gui/command_palette.cpp per FR-006 (contradicts)
- [X] T014 Add Page Up/Page Down and Home/End keyboard assertions to tests/gui/test_command_palette.cpp per FR-006 (partial)
