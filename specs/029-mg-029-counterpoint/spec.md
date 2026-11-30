# Feature Specification: MG-029 Counterpoint

**Feature Branch**: `main` (spec directory `029-mg-029-counterpoint`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-029 Counterpoint: Implement species-inspired voice independence and configurable consonance rules. Acceptance: Test contrary motion and prohibited parallels only in strict mode."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Strict vs free? → A: Strict forbids parallel perfects and requires perfect start/end; free allows them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Independent voices (Priority: P1)

First-species counterpoint is generated and checked with configurable consonance rules.

**Why this priority**: Counterpoint and orchestral writing.

**Independent Test**: 20 seeds generate violation-free counterpoint; parallels flagged only in strict mode; dissonance flagged.

**Acceptance Scenarios**:

1. **Given** a cantus in D dorian, **When** counterpoint generated, **Then** no violations in strict mode
2. **Given** parallel fifths, **When** checked in free mode, **Then** not flagged

### Edge Cases

- Infeasible cantus: typed failure after bounded search.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Generation MUST produce consonant, in-scale, in-range counterpoint preferring contrary motion.
- **FR-002**: Strict mode MUST forbid parallel perfect intervals and require perfect start/end.
- **FR-003**: The checker MUST report rule names per index.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 20/20 generated lines valid.
- **SC-002**: Parallel rule mode-dependent.

## Assumptions

- Western 12-TET theory; microtonal systems out of scope.
