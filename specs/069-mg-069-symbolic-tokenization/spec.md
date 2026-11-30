# Feature Specification: MG-069 Symbolic tokenization

**Feature Branch**: `main` (spec directory `069-mg-069-symbolic-tokenization`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-069 Symbolic tokenization: Implement note/time/velocity/program token codecs and optional MidiTok interoperability bridge. Acceptance: Roundtrip fixtures and explicit lossy quantization report."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Lossy cases? → A: Off-grid onsets, unlisted durations and velocity binning are counted with maximum timing error.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Symbolic tokenization (Priority: P1)

Note/time/velocity/program tokens round-trip with an explicit lossy quantization report; a MidiTok-style vocabulary is exported without requiring MidiTok.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: On-grid round trip exact; off-grid reported; invalid token refused; vocabulary > 100 tokens.

**Acceptance Scenarios**:

1. **Given** an off-grid onset, **When** tokenized, **Then** quantization reported

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Tokenization MUST round-trip on-grid material.
- **FR-002**: Lossy quantization MUST be reported.
- **FR-003**: Invalid tokens MUST be refused.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Round trip exact.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
