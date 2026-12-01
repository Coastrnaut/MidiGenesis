# Tasks: MG-403 Theme tokens

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/theme-contract.md](contracts/theme-contract.md), [data-model.md](data-model.md)
**Tests**: required (constitution V, test-first). Red phase recorded before implementation.

## Phase 1: Setup

- [X] T001 Embed docs/round3/design/icons/*.svg into mg_core at configure time in src/CMakeLists.txt (as the token file); register `core.shell_icons`, `core.shell_theme` in tests/shell.cmake, `test_theme_tokens` (+ `_200` at QT_SCALE_FACTOR 2) RUN_SERIAL and `docs.artwork`

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/core_standalone/shell_icons_check.cpp (16 icons parse, original title, in grid; 120 distinct pairs; status words have icon and label; refusals; exact arc end and radius; shell icon uses and save-state mapping "`saved`, `saved_to_file` -> saved; `saving`; `not_saved` -> not-saved; `save_failed` -> save-failed; `read_only` -> lock; `no_changes` -> none")
- [X] T003 [P] Write tests/core_standalone/shell_theme_check.cpp (resolution table for 4 choices x dark x high contrast; ids round trip; unknown -> system)
- [X] T004 [P] Write tests/gui/test_theme_tokens.cpp (themes on all views and the application palette; restart; system probe; icons beside text, drawn in the text colour, >= 3:1; track style per stable ID across views for 200 random sequences)
- [X] T005 [P] Write scripts/artwork_check.py (no image/resource files under src/ and include/; icon files = token icons, each titled as a MidiGenesis original MG-312 icon)
- [X] T006 Stubs include/midigenesis/shell/{icons,theme}.h + src/shell/{icons,theme}.cpp; record the failing run in .autonomy/evidence/MG-403/red-phase.log

## Phase 3: User Story 1 - one consistent theme (P1)

- [X] T007 [US1] Implement src/shell/theme.cpp
- [X] T008 [US1] MainWindow theme choice (`system` default, actionThemeSystem, exclusive checked actions, apply at start, application palette, system change follow, test probe) in src/gui/mainwindow.{h,cpp}
- [X] T009 [US1] StudioShell::applyTheme for the layered roll (palette with layer model), timelines and track manager in src/gui/studio_shell.{h,cpp}

## Phase 4: User Story 2 - semantic icons (P1)

- [X] T010 [US2] Implement src/shell/icons.cpp (subset parser, embedded icons, masks, uses, save-state mapping)
- [X] T011 [US2] src/gui/semantic_icons.{h,cpp}; icons on transport Play/Stop/Loop (src/gui/global_transport_bar.cpp) and `headerSaveIcon` (src/gui/project_header_bar.{h,cpp}); recolour on theme change

## Phase 5: User Story 3 - stable track colours (P2)

- [X] T012 [US3] Track manager colour changes reach the roll palette (layer model) in src/gui/studio_shell.cpp; cross-view equality covered by T004

## Phase 6: Polish

- [X] T013 [P] keyboard.md row for actionThemeSystem; capability-map rows (actionThemeSystem, headerSaveIcon); docs/round3/ux/theme-tokens.md
- [X] T014 [P] Research note docs/round3/research/mg-403-theme-tokens.md; sources S762, S763; research checks
- [X] T015 Release build, targeted ctest incl. contrast, non-colour cues, palette, shell and keyboard suites; Qt-free core build + core ctest; logs in .autonomy/evidence/MG-403/

## Dependencies

T001 -> T002-T006 (red) -> US1 (T007-T009) -> US2 (T010-T011) -> US3 (T012) -> Polish.

## Implementation strategy

MVP = US1 (a consistent theme). US2 adds icons; US3 closes the custom-colour gap.

## Phase 7: Convergence

- [X] T016 Re-read the system theme on a system theme-change event as well as on the colour-scheme hint (the Windows high-contrast switch may not change the colour scheme) in src/gui/mainwindow.cpp per FR-003 (partial)
