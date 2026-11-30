# Feature Specification: MG-024 Harmonic grammar

**Feature Branch**: `main` (spec directory `024-mg-024-harmonic-grammar`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-024 Harmonic grammar: Generate weighted functional progressions and cadences with genre controls. Acceptance: Seeded samples obey chosen grammar and duration; intentional exceptions labeled."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: How are genre controls expressed? → A: One weighted transition grammar per genre and mode (pop, classical, jazz, trance, ambient, modal × major/minor).
- Q: Exceptions? → A: Optional rate; each exception labeled with a note.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Seeded progressions obey grammar and length (Priority: P1)

Weighted functional progressions of exact length end with the requested cadence; exceptions are explicit.

**Why this priority**: Harmonic backbone of every song.

**Independent Test**: 12 grammars × 40 seeds: exact 16 bars, legal transitions, authentic ending; exceptions labeled and reproducible; indivisible duration rejected.

**Acceptance Scenarios**:

1. **Given** seed 5, **When** generated twice, **Then** identical progressions
2. **Given** bars=3, 2 bars per chord, **When** requested, **Then** typed failure

### Edge Cases

- Unreachable cadence in requested length: typed failure.
- Exceptions never break reachability of the cadence.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Progressions MUST be sampled from weighted grammar transitions using the seeded RNG.
- **FR-002**: Total duration MUST equal the request exactly.
- **FR-003**: The final cadence type MUST be honored or a typed failure returned.
- **FR-004**: Out-of-grammar chords MUST be optional and labeled.
- **FR-005**: Grammars MUST exist for at least six genre families in major and minor.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 480 sampled progressions all valid.
- **SC-002**: Exceptions labeled 100%.
- **SC-003**: Half cadence request honored.

## Assumptions

- Western 12-TET theory; microtonal systems out of scope.
