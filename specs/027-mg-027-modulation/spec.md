# Feature Specification: MG-027 Modulation

**Feature Branch**: `main` (spec directory `027-mg-027-modulation`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-027 Modulation: Plan key changes via pivots or explicit transition events. Acceptance: New key and cadence appear at requested boundaries; no unintended changes."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Pivot preference? → A: Common triad with predominant function in the new key; otherwise direct V7→I.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Key changes land where requested (Priority: P1)

A modulation to a new key at a given bar uses a pivot chord when one exists, cadences in the new key at the boundary and records the key change.

**Why this priority**: Long-form songs modulate.

**Independent Test**: C→G pivot; C→F# direct; applyModulation writes key change at bar 8 and ends on the new tonic; locked overlap refused.

**Acceptance Scenarios**:

1. **Given** C major to G major at bar 8, **When** applied, **Then** key change at bar 8 and final chord G
2. **Given** negative bar, **When** applied, **Then** rejected

### Edge Cases

- Locked chords in the modulation window: refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Modulation plans MUST prefer a pivot chord and fall back to a direct dominant approach.
- **FR-002**: The new key MUST be confirmed by an authentic cadence.
- **FR-003**: The key change MUST be recorded at the requested bar with no other key changes introduced.
- **FR-004**: Locked harmony MUST not be overwritten.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2/2 plan methods correct.
- **SC-002**: Key change bar exact.

## Assumptions

- Western 12-TET theory; microtonal systems out of scope.
