# Specification Quality Checklist: A cut-off or empty Claude Code reply is a typed failure

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

## Content Quality

- [ ] No implementation details (languages, frameworks, APIs)
- [ ] Focused on user value and business needs
- [ ] Written for non-technical stakeholders
- [ ] All mandatory sections completed

## Requirement Completeness

- [ ] No [NEEDS CLARIFICATION] markers remain
- [ ] Requirements are testable and unambiguous
- [ ] Success criteria are measurable
- [ ] Success criteria are technology-agnostic (no implementation details)
- [ ] All acceptance scenarios are defined
- [ ] Edge cases are identified
- [ ] Scope is clearly bounded
- [ ] Dependencies and assumptions identified

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria
- [ ] User scenarios cover primary flows
- [ ] Feature meets measurable outcomes defined in Success Criteria
- [ ] No implementation details leak into specification

## Notes

- Boxes stay open on the lead's instruction; reviewed at the checklist step. Product-facing names (codes, test names, record
  fields) and constitution constraints are not implementation details (CLAUDE.md Spec Kit section). Source locations in the
  Background section are facts for the reader, not design.
