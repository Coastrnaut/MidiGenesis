# Feature Specification: MG-035 Melodic variation

**Feature Branch**: `main` (spec directory `035-mg-035-melodic-variation`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-035 Melodic variation: Apply ornament, passing notes, neighbors, syncopation and octave variation. Acceptance: Preserve locked notes and rhythmic span; changes remain within chosen style rules."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What may variation change? → A: Only unlocked notes; ornaments, passing and neighbor tones, syncopation, octave displacement inside the original span.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Melodic variation within style rules (Priority: P1)

Variations add ornaments, passing/neighbor tones, syncopation and octave shifts while preserving locked notes and the rhythmic span.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: Locked notes byte-identical; span preserved; in-scale; deterministic.

**Acceptance Scenarios**:

1. **Given** locked notes, **When** varied, **Then** they are unchanged

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Locked notes MUST be preserved exactly.
- **FR-002**: Variation MUST stay within the original time span.
- **FR-003**: New pitches MUST be scale tones.
- **FR-004**: Output MUST be deterministic for a seed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 locked changes.
- **SC-002**: Span preserved.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
