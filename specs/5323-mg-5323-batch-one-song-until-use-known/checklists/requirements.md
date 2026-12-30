# Specification Quality Checklist: A song batch makes one song at a time until it knows what one song uses

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-29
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

- Boxes are ticked only from an outside reader's written report (tick rule, 2026-12-26). The writer's own look at each item is in the lines below; it is no tick.
- Commands, codes, event names and test names in the spec are what the person or the test runner sees (CLAUDE.md, "Generic requirements.md items").
- Writer's look, item by item: content quality 1-4 seem met (names of commands, codes and tests only; the gap and each story start from paid songs that are lost).
  Completeness: no marker; every FR has a row in the test table; SC-001 to SC-005 are counts; the edge cases name the eight that the order asks for (planned use,
  default of 8, no five-hour figure, a first song that fails, is refused or times out, a batch started again, two batches, extra usage, the words). Scope: a rule for
  the whole login is out. Readiness: stories 1 to 3 cover start, pause and words; SC-002 and US2 say what "no usable full reading" is.
