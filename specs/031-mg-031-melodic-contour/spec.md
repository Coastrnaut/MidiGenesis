# Feature Specification: MG-031 Melodic contour

**Feature Branch**: `main` (spec directory `031-mg-031-melodic-contour`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-031 Melodic contour: Generate bounded phrases with contour targets, rests and climax notes. Acceptance: Ascending, arch and descending contours tested; no out-of-range notes."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Which contour shapes? → A: Ascending, descending, arch, inverted arch, wave, flat; climax position configurable.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Phrases follow a contour (Priority: P1)

Bounded phrases follow a chosen contour with rests and a climax note, snapping strong beats to chord tones.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: Ascending/descending correlation > 0.6 over 10 seeds each; arch peak in middle half; range respected; inverted range rejected.

**Acceptance Scenarios**:

1. **Given** an ascending contour, **When** a 4-bar phrase is generated, **Then** pitch rises over time (r > 0.6)
2. **Given** low above high, **When** requested, **Then** rejected

### Edge Cases

- Edges never rest.
- Durations clipped at the phrase end.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phrases MUST follow the requested contour shape.
- **FR-002**: Notes MUST stay within the configured range and phrase span.
- **FR-003**: Rests MUST be probabilistic but never at phrase edges.
- **FR-004**: Strong beats SHOULD use chord tones when harmony is present.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 20/20 directional phrases correlate > 0.6.
- **SC-002**: 0 out-of-range notes.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
