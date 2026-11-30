# Feature Specification: MG-054 Cellular automata

**Feature Branch**: `main` (spec directory `054-mg-054-cellular-automata`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-054 Cellular automata: Implement elementary automata and Life mappings for rhythm and harmony. Acceptance: Known rules reproduce reference generations; bounded grid and mapping."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Boundary condition? → A: Periodic (toroidal) for elementary CA and Life; grids bounded by a cell budget.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cellular automata (Priority: P1)

Elementary automata and Conway's Life reproduce reference generations and map to rhythm and harmony.

**Why this priority**: Mathematical composition engine required by the catalog and song engine.

**Independent Test**: Rule 30/90/110 rows and a Life glider match tests/oracles/math_oracle.py; oversized grid refused; invalid rule refused.

**Acceptance Scenarios**:

1. **Given** rule 30 from one cell, **When** 5 generations, **Then** the classic pattern

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Elementary CA MUST reproduce reference generations for any rule 0..255.
- **FR-002**: Life MUST step on a torus.
- **FR-003**: Grids MUST be bounded.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Oracle match for 3 rules and glider.

## Assumptions

- Mappings target musical structure (degrees, durations, accents), never arbitrary raw note numbers.
