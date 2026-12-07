# Specification Quality Checklist: mg_evidence results and cards (MG-912)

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

- Product-facing names (the `mg_evidence` commands, CTest names, schema ids, the Python oracle `python -I`) are
  contract names under the CLAUDE.md rule, not implementation details. The audience is the evidence pipeline's
  operators (engineering and research); "non-technical" is read as "no internal function or class names".
- The exit-code change of `results write|check` (Python exit 1 -> outcome, exit 0) is stated in FR-001/FR-002 as a decision, not an open question.
