# Feature Specification: MG-071 MIDI-LLM adapter

**Feature Branch**: `main` (spec directory `071-mg-071-midi-llm-adapter`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-071 MIDI-LLM adapter: Research text-to-MIDI Llama-derived model and tokenizer; integrate approved weights via optional backend. Acceptance: Mock and schema tests; real inference evidence or explicit blocker."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Tokenizer? → A: MidiGenesis REMI-style tokens; model-specific tokenizer integration awaits approval.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - MIDI-LLM adapter (gated) (Priority: P1)

Text-to-MIDI LLM adapter behind the worker protocol with schema validation; real weights blocked.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: Adapter refuses; schema/mock tests pass.

**Acceptance Scenarios**:

1. **Given** unapproved manifest, **When** connect, **Then** blocked

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The adapter MUST be gated by manifest approval.
- **FR-002**: Mock and schema tests MUST pass.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Blocked state verified.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
