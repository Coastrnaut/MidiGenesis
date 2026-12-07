# Specification Quality Checklist: mg_evidence equiv (MG-907)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs)
- [x] Focused on user value and business needs
- [x] Written for non-technical stakeholders
- [x] All mandatory sections completed

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain
- [x] Requirements are testable and unambiguous
- [x] Success criteria are measurable
- [x] Success criteria are technology-agnostic (no implementation details)
- [x] All acceptance scenarios are defined
- [x] Edge cases are identified
- [x] Scope is clearly bounded
- [x] Dependencies and assumptions identified

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria
- [x] User scenarios cover primary flows
- [x] Feature meets measurable outcomes defined in Success Criteria
- [x] No implementation details leak into specification

## Notes

- Product-facing names (the `equiv compare|run|export|report` commands, the schema ids, diagnostic codes such as
  `evidence.refused.class_i_run`, CTest names) and constitution-mandated constraints (no registered mode, no holdout,
  dev/synthetic/planted inputs only) are named on purpose: they are the contract, not implementation details. The
  tolerances and the closed cause list are quoted from reproduction-rules.md because they are the acceptance.
- Validation pass 1: all items pass.
