# Feature Specification: MG-066 Phrase generation with LLM

**Feature Branch**: `main` (spec directory `066-mg-066-phrase-generation-with-llm`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-066 Phrase generation with LLM: Request bounded structured notes or transformations rather than unchecked code. Acceptance: Validate pitches/ticks/roles and recover from invalid JSON without overwriting locked tracks."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What may an LLM produce? → A: Only bounded structured note JSON inside the phrase window and instrument range; never code.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Phrase generation with LLM (Priority: P1)

Model phrase JSON is validated (pitch, ticks, window) and applied only to unlocked tracks; invalid output falls back deterministically.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: Invalid notes rejected; junk replies → catalog fallback; locked track refused unchanged; valid mock phrase replaces only the window.

**Acceptance Scenarios**:

1. **Given** a locked track, **When** LLM phrase requested, **Then** refused, notes unchanged

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phrase notes MUST be validated against window and range.
- **FR-002**: Locked tracks/notes MUST never change.
- **FR-003**: Invalid output MUST fall back to a deterministic strategy.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Lock and fallback verified.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
