# Tasks: MG-453 Region instructions

**Input**: spec.md, plan.md, data-model.md, contracts/region-instructions.md, research.md
**Tests**: required (test-first, red-phase log).

## Phase 1: Setup

- [X] T001 Register `core.region_instructions` in tests/composer_review.cmake
- [X] T002 [P] Register source S811 (docs/research/sources.json, source-register.md, research-review.md) and write docs/round3/research/mg-453-region-instructions.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/orchestration/region_instructions.h with failing stubs in src/orchestration/region_instructions.cpp
- [X] T004 Write tests/core_standalone/region_instructions_check.cpp (3-track 16-bar fixture with a 3/4 change, locked note, chords); record red phase in .autonomy/evidence/MG-453/

## Phase 3: User Story 1 - Instruction and payload scope (P1)

- [X] T005 [US1] Implement resolveInstruction: "1 <= fromBar <= toBar <= 100000", "text 1..2000 bytes", "0..64 tracks that exist", "0..512 notes of scoped tracks starting inside the bars", "0..16 constraints 1..500 bytes", role in builtinRoleProfiles; tick range from the time map; omitted counts; locked items
- [X] T006 [US1] Implement instructionPayload (`mg.region.instruction.payload/1`, only in-scope notes and overlapping chords) and the scope text
- [X] T007 [P] [US1] Write tests/gui/test_region_instruction_panel.cpp (names, keyboard, scope text, typing stores nothing)
- [X] T008 [US1] Implement src/gui/region_instruction_panel.{h,cpp}

## Phase 4: User Story 2 - No unrelated edits (P1)

- [X] T009 [US2] Implement checkInstructionPatch (MG-362 checkNotePatch + chosen-note rule, code ingest.instruction)

## Phase 5: User Story 3 - Durable instructions (P2)

- [X] T010 [US3] Implement save/list/load records (brief blob `mg.region.instruction/1`, event `region.instruction`, person only, read-only refused, hash verified)
- [X] T011 [US3] Wire Save and the saved-instruction list in the panel

## Phase 6: Polish

- [X] T012 [P] Capability map rows for the panel (docs/round3/ux/capability-map.md)
- [X] T013 Release build, targeted ctest, core-only build/ctest; logs and README in .autonomy/evidence/MG-453/
- [X] T014 research_check.py and governance/docs ctest subset

## Dependencies

T003 -> T004 -> US1 -> US2 -> US3 -> Polish.

## Optional real validation (not automated, not claimed)

Owner walkthrough with the piano-roll selection once the shell hosts the panel.

## Phase 7: Convergence

- [X] T015 Mark saved instructions written against an older song version than the branch head in src/gui/region_instruction_panel.cpp and assert it in tests/gui/test_region_instruction_panel.cpp per spec Clarifications (versioning) (partial)
