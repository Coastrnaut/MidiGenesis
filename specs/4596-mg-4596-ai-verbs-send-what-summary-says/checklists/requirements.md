# Specification Quality Checklist: The AI verbs send what the privacy summary says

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

- Boxes are left open on purpose for an outside reader who wrote neither spec nor code (group brief, steps 5 and 8).
- Writer's own pass (not a tick): no NEEDS CLARIFICATION markers; FR-003 and FR-005 wait for the owner's yes, which is a gate on implement, not an open question of scope.
- Product-facing names (CLI commands, MCP tools, diagnostic codes, test names) and file:line facts in "Facts" are evidence, not implementation details.
