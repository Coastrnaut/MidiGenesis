# Specification Quality Checklist: Files that guard money or an approval are never guessed

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

## Content Quality

- [ ] No implementation details (languages, frameworks, APIs) (source places only in the Background, as facts; file names, commands and refusal codes are product-facing)
- [ ] Focused on user value and business needs (limits and approvals that the person set)
- [ ] Written for non-technical stakeholders (plain English)
- [ ] All mandatory sections completed

## Requirement Completeness

- [ ] No [NEEDS CLARIFICATION] markers remain
- [ ] Requirements are testable and unambiguous (FR-001 defines the four states; FR-005, FR-007 list what counts as an earlier use)
- [ ] Success criteria are measurable
- [ ] Success criteria are technology-agnostic (no implementation details)
- [ ] All acceptance scenarios are defined (three stories; US3 moved to MG-4776)
- [ ] Edge cases are identified (first start, torn line, failed decision, a file that comes back)
- [ ] Scope is clearly bounded (MG-4852, MG-4874 and MG-4321 are named)
- [ ] Dependencies and assumptions identified

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria (FR-001..004: all stories; FR-005, 006: US2; FR-007..009, 018: US1; FR-010, 011: withdrawn; FR-012..016, 019..021: US4; FR-017: SC-005)
- [ ] User scenarios cover primary flows
- [ ] Feature meets measurable outcomes defined in Success Criteria (as specified; proven at implement)
- [ ] No implementation details leak into specification

## Notes

- 2026-12-26: all boxes are open again; the builder had ticked them. An outside reader judges them against the spec of this date.
