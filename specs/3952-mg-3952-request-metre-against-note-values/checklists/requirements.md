# Specification Quality Checklist: A note value in a request is not a metre

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) - the rules are about words and fractions
- [x] Focused on user value and business needs - User Story 1 starts from a song in the wrong metre
- [x] Written for non-technical stakeholders - examples are requests as typed
- [x] All mandatory sections completed - scenarios, requirements, success criteria

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain - none in the text
- [x] Requirements are testable and unambiguous - FR-001 to FR-003 give the lists and ranges
- [x] Success criteria are measurable - SC-001 to SC-004 are counts
- [x] Success criteria are technology-agnostic (no implementation details) - metres, notes and hashes only
- [x] All acceptance scenarios are defined - each story has Given/When/Then and a planted fault
- [x] Edge cases are identified - six groups
- [x] Scope is clearly bounded - FR-007 and Assumptions
- [x] Dependencies and assumptions identified - MG-3321, MG-3948, the adherence check

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria - FR-001 to FR-003 US1, FR-004 US2, FR-005 US3, FR-006 US4, FR-007 SC-004
- [x] User scenarios cover primary flows - typed request, studio brief, stored brief
- [x] Feature meets measurable outcomes defined in Success Criteria - SC-001 to SC-004 map to US1 to US4
- [x] No implementation details leak into specification - no file or function is named
