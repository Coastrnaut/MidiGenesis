# Tasks: Four guards on lab candidates

**Input**: design documents in `specs/2138-mg-2138-lab-tool-studio-lab-system-guard-part-2-of-2/`

**Tests**: one named test per acceptance criterion, each with planted cases that must be refused.

## Phase 1: User Story 1 - A rank leads to the song it was given to (P1)

**Goal**: every rank of a saved result gives one candidate, or says why it is stale.

**Independent test**: `backlog.cap_0512.ac01_resolve_ranked_item_unique_candidate`

- [X] T001 [US1] `resolveRanks` in include/midigenesis/evolution/lab_commands.h and src/evolution/lab_commands.cpp (FR-001 to FR-003)
- [X] T002 [US1] Option `--resolve` of `lab rank` in src/cli/studio/studio_lab.cpp (FR-004)
- [X] T003 [US1] Test program tests/cli/studio/lab/check/lab_rank_resolve_check.cpp and its entry in tests/core/CMakeLists.txt

## Phase 2: User Story 2 - A seed without effect is listed once (P1)

**Goal**: duplicates across seeds are neither measured nor listed.

**Independent test**: `backlog.cap_0512.ac02_skip_duplicate_fingerprint_lab_candi`

- [X] T004 [US2] Skip and record duplicates in src/generators/discovery_lab.cpp; `candidate(id)` follows a skipped id (FR-005, FR-006)
- [X] T005 [US2] Mode `seed-duplicates` in tests/tools/lab_tool.cpp, entry in tests/catalog/CMakeLists.txt
- [X] T006 [US2] Write the affected reports in tests/fixtures/lab/cycles again and list them in quickstart.md (FR-009)

## Phase 3: User Story 3 - The lab says when it cannot answer its question (P2)

**Goal**: two warnings in both reports.

**Independent test**: `backlog.cap_0512.ac03_warn_when_band_do_not_separate_candi`, `backlog.cap_0512.ac04_warn_when_hypothesis_factor_not_vari`

- [X] T007 [US3] Band warning in src/generators/discovery_lab.cpp (FR-007)
- [X] T008 [US3] Brief field `factor` ("1 to 64 characters, a-z, 0-9, _") and the factor warning in src/generators/discovery_lab.cpp (FR-008)
- [X] T009 [US3] Modes `band-warning` and `factor-warning` in tests/tools/lab_tool.cpp, entries in tests/catalog/CMakeLists.txt

## Phase 4: Polish

- [ ] T010 Governance rows for the new tests (dropped-tests table, order sites). The command catalogue and interface
  index are generated files that the lead writes once after the merge (cmake/regen_generated.cmake)
- [ ] T011 Run the tests; put each old behaviour back once, see its test fail, restore, and record it in quickstart.md

## Dependencies

T001 before T002 before T003. T004 before T005 and T006. T007 and T008 before T006 and T009 (same file). T010 and T011 last.

## Implementation Strategy

Each story can be accepted alone. The reports are written again once, after all report changes.
