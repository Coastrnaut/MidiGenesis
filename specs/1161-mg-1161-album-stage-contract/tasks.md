# Tasks: Album stage contract (MG-1161)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/album-stage-record.md](contracts/album-stage-record.md)

## Phase 1: Setup

- [X] T001 Register `album_stage_check` (CTest `album.stage_contract`) in tests/core/CMakeLists.txt with its row in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [X] T002 Record, build and canonical text (FR-001, FR-002, FR-004, FR-009, FR-013, FR-015) in include/midigenesis/composer/album_stage.h and src/composer/album_stage.cpp

## Phase 3: User Story 1 - One compact record per album stage (P1)

**Independent test**: `album.stage_contract`.

- [X] T003 [US1] Reading and refusals (FR-003, FR-011, FR-012, FR-017, FR-018) in src/composer/album_stage.cpp
- [X] T004 [US1] Stored fixture record in tests/fixtures/album_stage/lantern-hours.json
- [X] T005 [US1] Round trip, facts, planted bad records (FR-006) in tests/core_standalone/album_stage_check.cpp

## Phase 4: Polish

- [ ] T006 Run the album tests; report the split

## Dependencies

T001 to T006 in order. User stories 2 and 3 belong to MG-3823 and MG-3824 and have no task here.
