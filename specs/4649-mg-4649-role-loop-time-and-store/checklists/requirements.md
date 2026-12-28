# Specification Quality Checklist: A role's tool loop keeps its time budget

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-28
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

- Tick rule (C:/GIT/MidiGenesis-tmp/TICK-RULE.md): the builder ticks no box here; an outside reader confirms each item in writing.
- Builder's own pass (not a tick): no clarification markers; codes budget.time and maxMillis named because they are product-facing
  names (status codes, MG-832's term).
