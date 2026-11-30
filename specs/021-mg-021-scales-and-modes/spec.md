# Feature Specification: MG-021 Scales and modes

**Feature Branch**: `main` (spec directory `021-mg-021-scales-and-modes`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-021 Scales and modes: Implement chromatic, major/minor, modal, pentatonic and user scales with spelling. Acceptance: Reference fixtures across all pitch classes and transpositions."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which scales are built in? → A: 23 incl. church modes, minor variants, pentatonics, blues, whole-tone, octatonic, exotic modes.
- Q: Spelling rule? → A: Heptatonic: one letter per degree; others: key-signature preference.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Correct scales and note names (Priority: P1)

Generators query any scale in any key and get correct pitch classes, degrees across octaves, nearest scale pitch and correct spelling.

**Why this priority**: All melodic generation uses scales.

**Independent Test**: All transpositions of all scales; spelling fixtures for D dorian, Bb, F#, Gb major, A harmonic minor, D minor; 15 major keys use 7 letters.

**Acceptance Scenarios**:

1. **Given** D dorian, **When** spelled, **Then** D E F G A B C
2. **Given** any scale, any of 12 tonics, **When** pitch classes are requested, **Then** they equal tonic+intervals mod 12
3. **Given** a user scale with duplicates, **When** created, **Then** it is rejected

### Edge Cases

- Snapping ties resolve downward.
- Triple accidentals rejected.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The library MUST provide chromatic, major/minor variants, all seven modes, pentatonic and other common scales.
- **FR-002**: Users MUST define validated custom scales.
- **FR-003**: Degree↔pitch conversion MUST work across octaves including negative degrees.
- **FR-004**: Note spelling MUST use one letter per degree for seven-note scales.
- **FR-005**: Snapping MUST return the nearest in-scale pitch deterministically.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 23 scales × 12 transpositions verified.
- **SC-002**: 6 spelling fixtures exact.
- **SC-003**: 15/15 major keys use 7 distinct letters.

## Assumptions

- Western 12-TET theory; microtonal systems out of scope.
