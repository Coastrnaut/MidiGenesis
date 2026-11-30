# Feature Specification: MG-059 Algorithm catalog

**Feature Branch**: `main` (spec directory `059-mg-059-algorithm-catalog`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-059 Algorithm catalog: Document at least 100 individually named and versioned generation strategies or meaningful variants with parameter contracts. Acceptance: Catalog validator proves 100 distinct runnable entries, each with fixture and provenance; no aliases counted."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What counts as distinct? → A: Pairwise-distinct output on a shared random stream for two seeds; equal outputs are aliases and fail.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Documented algorithm catalog (Priority: P1)

At least 100 individually named, versioned strategies with parameter contracts, provenance and committed fixtures.

**Why this priority**: Mathematical composition engine required by the catalog and song engine.

**Independent Test**: 118 entries valid at fixture input; every parameter accepts min/max; no aliases; outputs match docs/catalog/fixtures.json in Debug and Release.

**Acceptance Scenarios**:

1. **Given** the builtin catalog, **When** validated, **Then** ≥100 distinct runnable entries

### Edge Cases

- Fixture regeneration is an explicit catalog_tool step.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalog MUST contain at least 100 distinct runnable strategies.
- **FR-002**: Each entry MUST have description, provenance, version and parameter contract.
- **FR-003**: Aliases MUST be detected and fail.
- **FR-004**: Each entry MUST have a committed fixture hash verified in Debug and Release.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 118 strategies, 0 aliases, 118/118 fixtures.

## Assumptions

- Mappings target musical structure (degrees, durations, accents), never arbitrary raw note numbers.
