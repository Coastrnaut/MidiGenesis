# Feature Specification: MG-072 MIDI-GPT adapter

**Feature Branch**: `main` (spec directory `072-mg-072-midi-gpt-adapter`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-072 MIDI-GPT adapter: Support controllable track infilling only if applicable code and weights terms permit; noncommercial weights not default. Acceptance: Masked track stays locked elsewhere; restricted weights cannot be bundled."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Noncommercial weights? → A: Never default and never bundled.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - MIDI-GPT infill adapter (gated) (Priority: P1)

Infill changes only the masked track window; other tracks stay byte-identical; restricted weights cannot be bundled.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: Mock infill: other tracks identical, outside-window notes kept, model notes clipped; locked masked track refused; noncommercial weights never default.

**Acceptance Scenarios**:

1. **Given** infill bars 8-12 of one track, **When** applied, **Then** all other tracks unchanged

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Infill MUST only modify the masked window of the selected track.
- **FR-002**: Locked tracks MUST be refused.
- **FR-003**: Restricted weights MUST NOT be bundled or default.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Byte-identical other tracks.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
