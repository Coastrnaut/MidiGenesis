# Feature Specification: MG-052 Fractal phrases

**Feature Branch**: `main` (spec directory `052-mg-052-fractal-phrases`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-052 Fractal phrases: Generate recursive motif subdivisions and hierarchical form under event budgets. Acceptance: Known recursion fixtures terminate and preserve measure totals."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: How is the event budget enforced? → A: maxEvents leaves; exceeding it returns fractal.budget; non-divisible spans return fractal.inexact.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recursive fractal phrases (Priority: P1)

Recursive subdivision of spans into hierarchical segments under event budgets with measure totals preserved.

**Why this priority**: Mathematical composition engine required by the catalog and song engine.

**Independent Test**: 8 leaves at depth 3; totals preserved with pruning; budget and inexact cases refused; Cantor rhythm exact.

**Acceptance Scenarios**:

1. **Given** depth 3, binary, **When** subdivided, **Then** 8 segments summing to the bar

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Subdivision MUST terminate within depth and event budgets.
- **FR-002**: Leaf durations MUST sum to the original span.
- **FR-003**: Inexact subdivisions MUST be refused.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Totals preserved in all fixtures.

## Assumptions

- Mappings target musical structure (degrees, durations, accents), never arbitrary raw note numbers.
