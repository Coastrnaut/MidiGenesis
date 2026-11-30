# Feature Specification: MG-076 Hybrid generation router

**Feature Branch**: `main` (spec directory `076-mg-076-hybrid-generation-router`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-076 Hybrid generation router: Select and combine rule, procedural, neural and LLM generators per track with deterministic fallback. Acceptance: Offline generation succeeds without model; routing metadata records actual engine."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What is recorded? → A: Requested engine, actual engine, kind, fallback flag and reason per role, in composition metadata.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hybrid generation router (Priority: P1)

Rule, procedural, neural and LLM engines are selected per track with deterministic fallback; offline generation always works.

**Why this priority**: Optional AI layer requirement; must never compromise the offline core.

**Independent Test**: Offline: LLM/neural fall back to catalog strategies, procedural kept; metadata records route; missing fallback refused.

**Acceptance Scenarios**:

1. **Given** an LLM lead engine offline, **When** composed, **Then** contour_arch used and recorded

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Routing MUST record requested and actual engines.
- **FR-002**: Unavailable engines MUST fall back deterministically.
- **FR-003**: Choices without a valid fallback MUST be refused.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Offline composition validated.

## Assumptions

- Mocks verify protocol behaviour only; musical quality and real inference are not claimed.
