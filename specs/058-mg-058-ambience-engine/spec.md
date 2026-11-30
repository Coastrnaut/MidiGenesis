# Feature Specification: MG-058 Ambience engine

**Feature Branch**: `main` (spec directory `058-mg-058-ambience-engine`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-058 Ambience engine: Combine slow stochastic changes, drones, tonal textures and evolving patterns. Acceptance: Long composition has defined duration, no unbounded note density."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Density limit? → A: maxNotesPerBar onsets per bar; drones span to the exact end.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Generative ambience (Priority: P1)

Drones, slow swells and sparkles over long spans with defined duration and bounded density.

**Why this priority**: Mathematical composition engine required by the catalog and song engine.

**Independent Test**: 64 bars: in range, ≤ cap per bar, drone reaches the exact end; zero bars refused.

**Acceptance Scenarios**:

1. **Given** 64 bars, **When** generated, **Then** no bar exceeds the cap

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Ambience MUST end exactly at the requested duration.
- **FR-002**: Per-bar onset density MUST not exceed the cap.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 64/64 bars within cap.

## Assumptions

- Mappings target musical structure (degrees, durations, accents), never arbitrary raw note numbers.
