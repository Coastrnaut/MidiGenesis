# Feature Specification: MG-051 Generator registry

**Feature Branch**: `main` (spec directory `051-mg-051-generator-registry`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-051 Generator registry: Define pure typed generator contracts, capability manifests, schemas and seed control. Acceptance: Register/version/disable generators; invalid settings rejected."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Where are settings validated? → A: In the registry: unknown or out-of-range parameters are refused before the strategy runs; defaults are filled.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Typed generator contracts (Priority: P1)

Strategies register with versioned capability info, parameter schemas and provenance; they can be disabled and are seeded per strategy.

**Why this priority**: Mathematical composition engine required by the catalog and song engine.

**Independent Test**: Duplicate/invalid registration refused; defaults applied; unknown/out-of-range params refused; disabled refused; same seed same output.

**Acceptance Scenarios**:

1. **Given** a parameter outside its bounds, **When** run, **Then** refused
2. **Given** a disabled strategy, **When** run, **Then** refused

### Edge Cases

- Generators cannot emit outside their span (registry clamps and filters).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Strategies MUST declare id, name, version >= 1, category, roles, description, provenance and parameter specs.
- **FR-002**: Registration MUST refuse duplicates and invalid parameter specs.
- **FR-003**: Runs MUST validate parameters, fill defaults and use a per-strategy seed substream.
- **FR-004**: Disabled strategies MUST be refused but remain listed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 11 contract assertions pass.

## Assumptions

- Mappings target musical structure (degrees, durations, accents), never arbitrary raw note numbers.
