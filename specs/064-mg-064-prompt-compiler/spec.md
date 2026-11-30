# Feature Specification: MG-064 Prompt compiler

**Feature Branch**: `main` (spec directory `064-mg-064-prompt-compiler`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-064 Prompt compiler: Translate genre, emotion, tempo, duration, instrumentation and creativity into structured constraints. Acceptance: Prompt fixtures preserve explicit choices and flag conflicting requests."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: How are conflicts handled? → A: Explicit choices are kept and conflicts are flagged (e.g. tempo atypical for genre, multiple keys).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Prompt compiler (Priority: P1)

Natural language prompts compile into structured constraints for genre, mood, tempo, key, meter, duration, instruments, creativity and complexity.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: Trance prompt fully parsed; conflicting prompt flags ≥2 conflicts; waltz/complexity/duration parsed; empty prompt yields nothing.

**Acceptance Scenarios**:

1. **Given** '... 132 BPM in D minor, about 5 minutes', **When** compiled, **Then** tempo 132, key D minor, 300 s

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Explicit user choices MUST be preserved.
- **FR-002**: Conflicting requests MUST be flagged, not silently resolved.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 prompt fixtures exact.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
