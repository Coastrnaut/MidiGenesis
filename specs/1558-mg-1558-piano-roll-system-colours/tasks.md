# Tasks: Piano roll in the system high-contrast colours (MG-1558)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/system-contrast.md](contracts/system-contrast.md)

**Tests**: requested by the ledger acceptance (`backlog.cap_0192.ac03_roll_uses_system_contrast_palette`).

## Phase 1: Setup

- [X] T001 Confirm no new dependency or CMake option is needed (theme path in src/gui/mainwindow.cpp, palette in src/pianoroll/palette.cpp)

## Phase 2: Foundational (Qt-free)

- [X] T002 Add `SystemContrastPairs` and `withSystemContrast(RenderTheme, const SystemContrastPairs&)` to include/midigenesis/pianoroll/palette.h: background = rowAlt = window, text = gridBar = gridBeat = windowText, selection = highlight; "all four are opaque colours; a non-opaque value is made opaque"; every other member unchanged
- [X] T003 Implement `withSystemContrast` in src/pianoroll/palette.cpp
- [X] T004 [P] Extend tests/core_standalone/pianoroll_palette_check.cpp with planted pairs (alpha 0 inputs made opaque; track colour, note style and label ink unchanged)

## Phase 3: User Story 1 - Read the roll in my own high-contrast colours (P1)

**Goal**: the roll draws in the system pairs while the system high-contrast theme is on (System or High contrast choice).
**Independent test**: `mg_studio_tests test_theme_tokens systemContrastPairs` (offscreen, simulated system).

- [X] T005 [US1] Add `setSystemContrast(std::optional<SystemContrastPairs>)` to src/gui/pianoroll_raster.h/.cpp; apply after `makeRenderTheme` in `setTrackPalette` and on change
- [X] T006 [US1] Add `StudioShell::setSystemContrast` in src/gui/studio_shell.h/.cpp, passed to the layered roll before `applyTheme`
- [X] T007 [US1] In src/gui/mainwindow.h/.cpp add `setSystemContrastProbe`, read the four system colours on Windows (`GetSysColor`) only while the high-contrast flag is on and the choice is System or High contrast; with the system-theme probe set and no contrast probe, no pairs; pass to the shell in `applyResolvedTheme`
- [X] T008 [US1] Add slot `systemContrastPairs` to tests/gui/test_theme_tokens.cpp: pairs on (System and High contrast choices), selected-note outline and playhead in highlight, off again returns token colours, explicit Dark ignores pairs, live switch through a ThemeChange event
- [X] T009 [US1] Register `backlog.cap_0192.ac03_roll_uses_system_contrast_palette` in tests/qt/CMakeLists.txt (offscreen, RESOURCE_LOCK qt-offscreen, TIMEOUT 300)

## Phase 4: Polish

- [ ] T010 Build `mg_core_tests` and `mg_studio_tests` through the build token and run `core.pianoroll_palette` and `backlog.cap_0192.ac03` (+ `test_theme_tokens`) offscreen
- [ ] T011 Re-run the targeted tests after the final `git merge main`

## Dependencies

T002 → T003 → T005 → T006 → T007 → T008 → T009 → T010 → T011; T004 after T003.

## Parallel example

T004 (core check) can be written while T005..T007 are done.

## Implementation strategy

MVP = User Story 1 (the only story).
