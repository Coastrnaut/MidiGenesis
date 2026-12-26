# Specification Quality Checklist: Recovery listing, last branch, section move, dropped notes

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) — Requirements name outcomes only; the Input names what is on main for context (Requirements).
- [x] Focused on user value and business needs — Stories 1-4 state the musician's need (User Scenarios).
- [x] Written for non-technical stakeholders — Plain wording (User Scenarios).
- [x] All mandatory sections completed — Scenarios, Requirements, Success Criteria and Assumptions are filled (whole spec).

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain — No markers (searched).
- [x] Requirements are testable and unambiguous — FR-001..FR-007 each name a checkable outcome (Functional Requirements).
- [x] Success criteria are measurable — SC-001..SC-004 are counts and equality (Measurable Outcomes).
- [x] Success criteria are technology-agnostic (no implementation details) — SC-001..SC-004 name entries, heads, moves and notes only (Measurable Outcomes).
- [x] All acceptance scenarios are defined — Stories 1-2 have four and Stories 3-4 three Given/When/Then (Acceptance Scenarios).
- [x] Edge cases are identified — Edge Cases: unopenable copy, other song id, two moves, locked section, song kinds, no sending.
- [X] Scope is clearly bounded — Input gives the smallest readings; Assumptions name the GUI split, dependency and split (Input, Assumptions). (gate 4c review 2026-12-25: met on second look after reader aa4d's repair: Assumptions bound the scope to AC-1..AC-4 with the window work in MG-1643-gui and name the MG-1642 dependency; the item's words 'the proposed split' are stale, the size split was withdrawn)
- [x] Dependencies and assumptions identified — Assumptions name the MG-1642b dependency (Assumptions).

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria — FR-001..FR-007 map to Stories 1-4 (Requirements).
- [x] User scenarios cover primary flows — Recovery, reopen, move history and dropped notes are the four flows (User Stories 1-4).
- [x] Feature meets measurable outcomes defined in Success Criteria — SC-001..SC-004 follow from FR-001..FR-006 (Success Criteria).
- [x] No implementation details leak into specification — Only product-facing names (test names) appear (Requirements).

## Notes

- Product-facing names (studio commands, test names) are not implementation details (CLAUDE.md, Spec Kit section).
