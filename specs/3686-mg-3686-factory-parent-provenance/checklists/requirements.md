# Specification Quality Checklist: MG-3686 title-anchored briefs and per-parent provenance

**Purpose**: check that the specification is complete and of good quality before planning
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details. Product-facing names are allowed:
  - schema names;
  - reason codes;
  - accept and reprove section names;
  - the Qt-free rule required by the constitution.
- [x] Focused on user value: records that keep factory parents apart from O, and refusals of unrecorded parents.
- [x] Written for the reviewer, research and Music.
- [x] All mandatory sections completed.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain.
- [x] Requirements are testable and unambiguous: each refusal has a code and a planted case (SC-002).
- [x] Success criteria are measurable: 100% of attempts, one case per code, byte identity.
- [x] Success criteria are technology-agnostic.
- [x] All acceptance scenarios are defined: 4 + 8 + 5 Given/When/Then.
- [x] Edge cases are identified: reply mismatch, broken chain, holdout path, anchor mismatch.
- [x] Scope is clearly bounded:
  - R10-8 and O-5 are not built;
  - Music's experiment wiring is out of scope;
  - private outputs stay out of the repository.
- [x] Dependencies and assumptions are identified:
  - MG-3656, MG-3657 and MG-3679 (the run, post and envelope);
  - MG-3680 (the reprover);
  - accept (MG-3628);
  - decisions 225 and 228.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (FR-001..011 map to US1-3 and SC-001..004).
- [x] User scenarios cover the primary flows: record, refuse, historical.
- [x] The feature meets the measurable outcomes in Success Criteria.
- [x] No implementation details leak into the specification.

## Notes

- Guard rail (lead 2026-12-18): no number Music's lane uses may move. FR-009 states this, and SC-004 checks it.
