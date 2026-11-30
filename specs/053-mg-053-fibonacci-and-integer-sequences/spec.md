# Feature Specification: MG-053 Fibonacci and integer sequences

**Feature Branch**: `main` (spec directory `053-mg-053-fibonacci-and-integer-sequences`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-053 Fibonacci and integer sequences: Map sequence values to durations, accents and scale degrees with musical constraints. Acceptance: Known sequence output and normalization tests."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which sequences? → A: Fibonacci, Lucas, tribonacci, Pell, Padovan, Catalan, primes, Collatz, Thue-Morse, Rudin-Shapiro, Kolakoski, Golomb, Recaman, van der Corput, Fibonacci word, Stern, Nørgård, look-and-say.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Sequences as musical material (Priority: P1)

Integer sequences map to degrees, durations and accents through normalizing functions.

**Why this priority**: Mathematical composition engine required by the catalog and song engine.

**Independent Test**: Known values for 18 sequences (OEIS); degree/duration/accent normalization.

**Acceptance Scenarios**:

1. **Given** Fibonacci n=10, **When** generated, **Then** 0 1 1 2 3 5 8 13 21 34

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each sequence MUST reproduce its reference values.
- **FR-002**: Maps MUST normalize to bounded degrees, palette durations and accent levels.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 18/18 sequences exact.

## Assumptions

- Mappings target musical structure (degrees, durations, accents), never arbitrary raw note numbers.
