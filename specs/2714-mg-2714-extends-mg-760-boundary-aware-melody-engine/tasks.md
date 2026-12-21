# Tasks: Engines know where phrases and sections end, and use it (MG-2714)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/position-checks.md](contracts/position-checks.md)

## Phase 1: Setup

- [X] T001 Register both cases of `position_response_check` in tests/generators/CMakeLists.txt with rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - Engines are told (P1)

**Independent test**: `backlog.r8_441.ac02`.

- [X] T002 [US1] Recording engine and seam check (FR-002, FR-003) in tests/core_standalone/position_response_check.cpp

## Phase 4: User Story 2 - The content responds (P1)

**Independent test**: `backlog.r8_441.ac03`.

- [X] T003 [US2] Response, moved phrase end, planted blind engine, unchanged default (FR-001, FR-004, FR-005) in tests/core_standalone/position_response_check.cpp

## Phase 5: Polish

- [X] T004 Verify and cite the covered parts, state E17, write the parked split (FR-006, FR-007) in research.md
- [ ] T005 Run both tests and the MG-760 tests

## Dependencies

T001, T002, T003, T005 in order; T004 at any time.

## Implementation strategy

US1 first; US2 reuses its plans.
