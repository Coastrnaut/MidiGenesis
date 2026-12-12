# Tasks: Renaming a track or section leaves realised notes unchanged (MG-1271)

**Input**: spec.md, plan.md, data-model.md, contracts/cell-seed-keys.md, research.md

## Phase 1: Setup

- [ ] T001 Add `enum class CellSeedKeys { Name, Position }`, `cellSeedKeysName` ("name" | "position") and `CompileOptions::cellSeedKeys = CellSeedKeys::Name` with a comment that `Name` leaves every output byte-identical, in include/midigenesis/mgl/compiler.h

## Phase 2: Foundational

- [ ] T002 Add a cell key helper in src/mgl/compiler.cpp: `Name` -> "mgl/<track>/<section>"; `Position` -> "mgl/t<trackIndex>/s<j>" where j = "index of the first section entry with that name"; implement `cellSeedKeysName`

## Phase 3: User Story 1 - rename without new music (P1)

- [ ] T003 [US1] Use the helper for the engine, "/variation", "/tension" and "/tension_shape" substreams in src/mgl/compiler.cpp (FR-004)
- [ ] T004 [US1] Core check tests/core_standalone/mgl_rename_stable_check.cpp: inline plan (sections A and B, tracks LEAD and BASS, HARMONY, seed 7); with Position, renaming LEAD -> MELODY and B -> CHORUS (every use) gives identical canonical SMF bytes (names and markers normalised); with Name the same rename changes the LEAD notes (planted failure documented)

## Phase 4: User Story 2 - a real edit changes only its own cell (P1)

- [ ] T005 [US2] In the same check: changing one cell's engine parameter (BASS in section B) with Position changes BASS notes in section B only; LEAD notes and BASS notes of section A identical

## Phase 5: Polish

- [ ] T006 Register `core.mgl_rename_stable` in tests/generators/CMakeLists.txt (pattern "mgl_rename_stable_check: OK")
- [ ] T007 Build and run the check, `^core\.mgl_` and `^(governance|docs)\.` through the build/test token (after the quiet window ends); the existing MGL golden/fixture tests show the default unchanged (SC-003)

## Dependencies

T001 -> T002 -> T003 -> T004/T005 -> T006 -> T007. MVP: US1.
