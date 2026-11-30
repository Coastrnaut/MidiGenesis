# Feature Specification: MG-023 Roman numeral harmony

**Feature Branch**: `main` (spec directory `023-mg-023-roman-numeral-harmony`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-023 Roman numeral harmony: Functional chord labels, key-relative realization and secondary dominants. Acceptance: Known progressions transpose consistently and cadence examples verified."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Minor-key dominant? → A: Uppercase V/vii° use the raised leading tone.
- Q: Secondary notation? → A: X/Y with Y a diatonic degree; X interpreted in the major key of Y.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Functional labels realize in any key (Priority: P1)

Roman numerals (incl. sevenths, diminished, half-diminished, borrowed bVII/bVI/iv, secondary dominants) realize correctly in major and minor keys and cadences are classified.

**Why this priority**: Progression engines speak roman numerals.

**Independent Test**: Major/minor realization fixtures, 12-key transposition of I-vi-IV-V, cadence fixtures.

**Acceptance Scenarios**:

1. **Given** V7/ii in C, **When** realized, **Then** A7
2. **Given** V in A minor, **When** realized, **Then** E major (G#)
3. **Given** V→vi, **When** classified, **Then** deceptive

### Edge Cases

- Invalid numerals and empty secondary targets rejected.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Roman numerals MUST encode case quality, suffixes, accidentals and secondary targets.
- **FR-002**: Realization MUST follow the key (major, natural minor with raised leading tone, modes).
- **FR-003**: Transposition MUST be consistent across all keys.
- **FR-004**: Authentic, plagal, half and deceptive cadences MUST be classified.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 15 realization fixtures.
- **SC-002**: 48/48 transposed roots.
- **SC-003**: 6 cadence cases.

## Assumptions

- Western 12-TET theory; microtonal systems out of scope.
