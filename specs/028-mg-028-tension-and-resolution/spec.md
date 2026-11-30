# Feature Specification: MG-028 Tension and resolution

**Feature Branch**: `main` (spec directory `028-mg-028-tension-and-resolution`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-028 Tension and resolution: Represent harmonic tension targets and cadential resolution per section. Acceptance: Controlled examples distinguish tonic, dominant and unresolved intentional tension."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Tension scale? → A: 0..1 heuristic from function, quality and chromaticism; not a perceptual claim.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Tension targets and resolution (Priority: P1)

Chords get a tension estimate; sequences report resolved, unresolved or intentional-open endings.

**Why this priority**: Section planning uses tension arcs.

**Independent Test**: Tonic < predominant < dominant ≤ diminished; chromatic chords raise tension; ending labels.

**Acceptance Scenarios**:

1. **Given** …G7 C in C major, **When** analyzed, **Then** resolved
2. **Given** …F G7 marked intentional, **When** analyzed, **Then** intentional-open

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each chord MUST receive a bounded tension value.
- **FR-002**: Tonic, predominant and dominant functions MUST order monotonically.
- **FR-003**: Endings MUST be labeled resolved, unresolved or intentional-open.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Ordering holds for 5 reference chords.
- **SC-002**: All values within [0,1].

## Assumptions

- Western 12-TET theory; microtonal systems out of scope.
