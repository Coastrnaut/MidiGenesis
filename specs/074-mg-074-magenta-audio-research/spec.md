# Feature Specification: MG-074 Magenta audio research

**Feature Branch**: `main` (spec directory `074-mg-074-magenta-audio-research`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-074 Magenta audio research: Evaluate optional MIDI-conditioned audio generation as non-core experimental integration, not a MIDI generator. Acceptance: Capability report and mock or approved real preview; no dependency on unapproved models."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Is it a MIDI generator? → A: No: optional MIDI-conditioned audio preview research only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Magenta RealTime research (gated) (Priority: P1)

Audio-preview capability is reported through the worker protocol; no dependency on unapproved models.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: Adapter blocked; capability report via mock.

**Acceptance Scenarios**:

1. **Given** unapproved manifest, **When** connect, **Then** blocked

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Audio-model integration MUST stay optional and non-core.
- **FR-002**: A capability report MUST be available.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Blocked state verified.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
