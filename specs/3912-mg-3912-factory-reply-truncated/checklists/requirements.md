# Specification Quality Checklist: Factory reply cut off at the output limit (MG-3912)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) — names classes, codes, commands and record files that a person sees
- [x] Focused on user value and business needs — Input: a half song must not look finished
- [x] Written for non-technical stakeholders — Input and stories are in plain words
- [x] All mandatory sections completed — Scenarios, Requirements and Success Criteria are present

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain — none in the file; the answers are in Clarifications
- [x] Requirements are testable and unambiguous — FR-001 lists the two stop reasons, the class, state and code
- [x] Success criteria are measurable — SC-001 and SC-002 are counts, SC-003 to SC-006 are test runs
- [x] Success criteria are technology-agnostic (no implementation details) — SC-001..003 speak of replies, cells and tests
- [x] All acceptance scenarios are defined — 3, 2, 3, 6 and 5 scenarios for the five stories
- [x] Edge cases are identified — nine cases
- [x] Scope is clearly bounded — Assumptions: no re-reading of old runs, no higher limit by itself
- [x] Dependencies and assumptions identified — What already exists (MG-3668, MG-3689); three assumptions

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria — FR-001..005 and FR-008..020 map to a scenario or edge case; FR-006 and FR-007 are checked by reading
- [x] User scenarios cover primary flows — cut off, continued, continuation allowed, run again, rerun, unchanged replies, import and post
- [x] Feature meets measurable outcomes defined in Success Criteria — SC-001 and SC-002 Story 1, SC-003 Story 2, SC-004 Story 3, SC-005 Story 4, SC-006 Story 5
- [x] No implementation details leak into specification — reread in full; envelope and bench part are record names

## Notes

- Checked item by item against spec.md on 2026-12-22. Command names, options, codes and file names are the product's own
  interface, not implementation details (CLAUDE.md, checklist rule).
