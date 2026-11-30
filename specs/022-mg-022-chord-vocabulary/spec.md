# Feature Specification: MG-022 Chord vocabulary

**Feature Branch**: `main` (spec directory `022-mg-022-chord-vocabulary`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-022 Chord vocabulary: Triads, sevenths, extensions, inversions, suspensions and chord symbols. Acceptance: Parse and realize expected pitch classes; reject ambiguous symbols with diagnostics."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Is 'C2' accepted? → A: No: ambiguous (sus2 vs add9); diagnostic tells the user which to write.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Chord symbols parse and realize (Priority: P1)

Chord symbols for triads, sevenths, extensions, suspensions, altered dominants, slash chords and inversions parse to exact pitch classes and realize as voicings.

**Why this priority**: Harmony input and display.

**Independent Test**: 19 symbol fixtures, 9 rejection cases, inversion fixtures.

**Acceptance Scenarios**:

1. **Given** F#m7b5, **When** parsed, **Then** pitch classes {F#,A,C,E}
2. **Given** C2, **When** parsed, **Then** rejected as ambiguous
3. **Given** C in 1st inversion, **When** realized at C4, **Then** E4 G4 C5

### Edge Cases

- Unicode ø ° Δ aliases accepted.
- 6/9 slash is a quality, not a bass note.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Chord qualities MUST cover triads, sevenths, sixths, extensions (9/11/13), suspensions, altered dominants and power chords.
- **FR-002**: Symbols MUST parse root, accidental, quality alias and slash bass.
- **FR-003**: Ambiguous or unknown symbols MUST be rejected with diagnostics.
- **FR-004**: Realization MUST support inversions and slash bass.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 19/19 fixtures exact.
- **SC-002**: 9/9 invalid inputs rejected with messages.

## Assumptions

- Western 12-TET theory; microtonal systems out of scope.
