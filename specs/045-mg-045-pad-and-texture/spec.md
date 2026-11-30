# Feature Specification: MG-045 Pad and texture

**Feature Branch**: `main` (spec directory `045-mg-045-pad-and-texture`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-045 Pad and texture: Generate sustained voicings, evolving registers and sparse atmospheric layers. Acceptance: No unintended note gaps or density violations; expressive changes bounded."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Density limit? → A: maxSimultaneous (default 6) including the optional sparse layer.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pads and textures (Priority: P1)

Sustained voice-led pads cover every beat, evolve register and add an optional sparse layer within density bounds.

**Why this priority**: Required building block of the composition pipeline.

**Independent Test**: Every beat covered by ≥1 note and ≤ maxSimultaneous; in range.

**Acceptance Scenarios**:

1. **Given** 8 bars, **When** pad generated, **Then** no gaps

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Pads MUST cover chord spans without gaps.
- **FR-002**: Simultaneous notes MUST not exceed the density limit.
- **FR-003**: Register evolution MUST stay in range.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 32/32 beats covered.

## Assumptions

- Default meter 4/4 at 480 PPQ in fixtures; generators use the time map for other meters.
