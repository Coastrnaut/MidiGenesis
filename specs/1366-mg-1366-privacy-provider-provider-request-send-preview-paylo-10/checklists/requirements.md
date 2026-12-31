# Specification Quality Checklist: MG-1366 empty and cut-off replies

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [ ] No implementation details (languages, frameworks, APIs) - names behaviours and stable codes (product-facing diagnostics), not functions.
- [ ] Focused on user value and business needs - the person never sees an empty or half answer as an answer.
- [ ] Written for non-technical stakeholders - plain stories.
- [ ] All mandatory sections completed - present.

## Requirement Completeness

- [ ] No [NEEDS CLARIFICATION] markers remain - none.
- [ ] Requirements are testable and unambiguous - FR-001/002 state exact stop and content conditions.
- [ ] Success criteria are measurable - SC-001..003 counts.
- [ ] Success criteria are technology-agnostic - replies and answers.
- [ ] All acceptance scenarios are defined - 3 + 3 + 1.
- [ ] Edge cases are identified - refusal, streaming, earlier mapping callers, no usage.
- [ ] Scope is clearly bounded - AC-2 is existing (MG-2153); tool-call truncation stays MG-1954.
- [ ] Dependencies and assumptions identified - Assumptions and "What already exists".

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria - FR to scenario mapping.
- [ ] User scenarios cover primary flows - empty, cut-off, reference.
- [ ] Feature meets measurable outcomes defined in Success Criteria - yes.
- [ ] No implementation details leak into specification - "one response normaliser" is the behaviour location, named without code.

## Notes

- Each item judged against the section named after it.

Reopened 2026-12-31: the specification changed. To be judged again by a reader.
