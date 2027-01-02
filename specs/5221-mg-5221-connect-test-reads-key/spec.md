# Feature Specification: The connect test reads its practice key back first

**Feature Branch**: `feat/small-s2-cost-consent`

**Created**: 2027-01-01

**Status**: Draft

**Input**: MG-5221: "The connect test reads its mock key back before the preflight." In gate 8 the test failed once with "all keys used up" right after it had stored its practice key. Nobody could see whether the key store or the key rule was at fault.

## Clarifications

### Session 2027-01-01

Answered by the building agent; no person was asked.

- Q: Does the test try again when the key isn't there? → A: No. It stops and says that the store is at fault.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A store fault is named as one (Priority: P1)

**Why this priority**: a wrong name sends the search in the wrong direction.

**Independent Test**: the test itself.

**Acceptance Scenarios**:

1. **Given** the practice key was stored, **When** the store gives it back, **Then** the test goes on as before.
2. **Given** the store gives back nothing or another text, **When** the test looks, **Then** it fails before the preflight with a sentence that names the store.

### Edge Cases

- The failure sentence never shows a key, not even the practice one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The test MUST read the practice key back right after storing it and before the preflight.
- **FR-002**: When that fails, it MUST name the store as the cause, without the key's text.
- **FR-003**: No product code changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The next fault of this kind is named "credential store", not "keys used up".

## Assumptions

- Since MG-4831 the practice store is in memory, so the fault of gate 8 is unlikely to come back; the look costs nothing.
