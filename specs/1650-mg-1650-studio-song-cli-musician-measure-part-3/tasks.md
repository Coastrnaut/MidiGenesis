# Tasks: Command palette music-term synonyms and an exact selection target

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/palette-target.md](contracts/palette-target.md)

**Tests**: requested (`backlog.cap_0234.ac03_palette_music_term_synonyms`, `core.shell_palette`).

## Phase 1: Setup

- [X] T001 Register `backlog.cap_0234.ac03_palette_music_term_synonyms` (`mg_studio_tests test_command_palette musicSynonymsListKeysAndTarget`, offscreen, timeout) in `tests/qt/CMakeLists.txt`

## Phase 2: User Story 1 - Find a command by the musical word I know (P1)

- [X] T002 [US1] Add the new commands to the known list and the new synonyms to the music-term queries in `tests/core_standalone/shell_palette_check.cpp`, plus a target-text case (command, panel, setting, no keys, unavailable)
- [X] T003 [US1] Add the synonyms to `paletteAliases()` and `paletteTargetText()` in `include/midigenesis/shell/palette.h` and `src/shell/palette.cpp`
- [X] T004 [US1] Show "Selected: <target text>" in the status line on every selection change in `src/gui/command_palette.cpp`
- [X] T005 [US1] Add the slot `musicSynonymsListKeysAndTarget` to `tests/gui/test_command_palette.cpp` (both shells; each synonym in the first three; keys in the row when the entry has keys; Down, Up, End move the selection and the status line names the target)

## Phase 3: Polish

- [X] T007 Build Release and run `core.shell_palette`, the acceptance test and the palette Qt tests

## Dependencies

T003 before T004 and T005.

- Deferred (not a task of this branch): the `tests/test-audit.tsv` row comes from the lead's census regeneration (`mg_repo_check test-audit --write` on the release census); owner rule 2026-12-19, minimal builds and own tests, leaves it to the gate.

## Converge 2026-12-19

Assessed the code against spec, plan and tasks after the targeted build: no unbuilt work; nothing appended.
