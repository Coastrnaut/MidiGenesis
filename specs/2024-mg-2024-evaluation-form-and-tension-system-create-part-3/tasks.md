# Tasks: MG-2024 label material reuse

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/label-material.md](contracts/label-material.md)
**Tests**: requested by the acceptance (`generators.label_material_reuse`).

## Phase 1: Setup

- [ ] T001 Register test program `label_material_check` (runner mg_core_tests, links mg_core) as `generators.label_material_reuse` with PASS_REGULAR_EXPRESSION "label_material_check: OK" in tests/generators/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Add `bool shareLabelMaterial = false;` with its comment (opt-in; false = the exact existing route) to ComposeRequest in include/midigenesis/generators/song.h

## Phase 3: User Story 1 - choruses that come back as the same chorus (P1)

**Independent test**: pop form, seeds 1..5, flag on: chorus2/chorus3 equal chorus1 and verse2 equals verse1 (chords and every track's notes by offset); flag off: unchanged and choruses differ.

- [ ] T003 [US1] After planSections, build the share plan when the flag is on: section j shares with the first i < j with equal non-empty type, bars, energy, tension (both absent or equal) and, with an arrangement template, equal role lists, in src/generators/song.cpp
- [ ] T004 [US1] At the harmony step, for a sharing section copy section i's chord events moved by (start j - start i) instead of generating a progression (no harmony stream draw), in src/generators/song.cpp
- [ ] T005 [US1] After groove and humanization (before lyric, channels and final-chorus lift), replace in every track the notes starting in section j with section i's notes moved by the same offset, and add the report note "section <j>: shares <i>'s material (label <type>)", in src/generators/song.cpp
- [ ] T006 [US1] Write `shareLabelMaterial` in the song package only when true and read it with default false in src/export/package.cpp
- [ ] T007 [US1] Test: shared choruses and verses equal by offset on seeds 1..5 with humanize on; flag off equals a second off-run and differs between chorus1 and chorus2 for at least one seed; report notes present; package round trip keeps the flag, in tests/core_standalone/label_material_check.cpp

## Phase 4: User Story 2 - sections that cannot share are named (P2)

- [ ] T008 [US2] For same-type sections that fail a condition add "section <j>: not shared with <i> (<reason>)" with reason length/energy/tension/parts differ, in src/generators/song.cpp
- [ ] T009 [US2] Test: explicit form chorus 16 bars + chorus 8 bars is not shared and reported "length differs"; final-chorus lift with the flag on transposes only the final chorus after sharing, in tests/core_standalone/label_material_check.cpp

## Phase 5: Polish

- [ ] T010 Build mg_core_tests and run `ctest -R "label_material_reuse|song|package"` (targeted generator and package tests) through the test token

## Dependencies

T001, T002 → T003 → T004, T005 → T006 → T007; T008 after T003; T009 after T008. 
