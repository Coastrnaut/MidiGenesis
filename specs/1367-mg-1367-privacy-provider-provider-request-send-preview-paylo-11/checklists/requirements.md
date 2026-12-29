# Specification Quality Checklist: MG-1367 offline silence, timing text, key-check audit, egress events

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) - behaviours, counters and record fields only.
- [x] Focused on user value and business needs - offline privacy and accountable contacts.
- [x] Written for non-technical stakeholders - stories in plain words.
- [x] All mandatory sections completed - present.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain - none; packet capture substitute in Assumptions.
- [x] Requirements are testable and unambiguous - FR-001..007 with words, fields and states listed.
- [x] Success criteria are measurable - SC-001..004 counts.
- [x] Success criteria are technology-agnostic - states, words, entries, events.
- [x] All acceptance scenarios are defined - US1-US3 scenarios; US4 moved to MG-4764 with its scenarios.
- [x] Edge cases are identified - person's words, CLI route, offline key check, event bound.
- [x] Scope is clearly bounded - AC-5 existing (MG-1228); packet capture manual.
- [x] Dependencies and assumptions identified - "What already exists", Assumptions (G018 overlap, MG-1371 exception).

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria - FR-001 US1, FR-002 US2, FR-003 US3, FR-004 US4 (moved to MG-4764), FR-005 US5, FR-006/007 Edge Cases and tests.
- [x] User scenarios cover primary flows - five ACs.
- [x] Feature meets measurable outcomes defined in Success Criteria - yes.
- [x] No implementation details leak into specification - transport and census named as existing behaviour only.

## Notes

- Each item judged against the section named after it.
