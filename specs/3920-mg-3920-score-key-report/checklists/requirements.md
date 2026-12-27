# Specification Quality Checklist: Score export keeps or reports every key change (MG-3920)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) — Requirements name only product-facing report kinds and the test name (allowed by CLAUDE.md); no function or file names.
- [x] Focused on user value and business needs — User Story 1: nothing goes missing from a score without notice.
- [x] Written for non-technical stakeholders — Input context and User Story 1 use musical terms (bar, key, signature).
- [x] All mandatory sections completed — User Scenarios, Requirements and Success Criteria are filled.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain — none; Clarifications records two defaults.
- [x] Requirements are testable and unambiguous — FR-001/FR-002 give kind, disposition and detail text; FR-004 is a byte check.
- [x] Success criteria are measurable — SC-001 100%, SC-002 planted fault refused, SC-003 pins unchanged.
- [x] Success criteria are technology-agnostic (no implementation details) — SC-001..003 speak of score, report and pins only.
- [x] All acceptance scenarios are defined — Scenarios 1-4 cover FR-001..FR-004.
- [x] Edge cases are identified — Edge Cases: after the last measure, three in a bar, bar 1, percussion.
- [x] Scope is clearly bounded — Input: AC-1 only; AC-3..AC-6 are MG-3921..3924.
- [x] Dependencies and assumptions identified — Assumptions: goldens re-check, shared file with MG-3916/3917.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria — FR-001 scenario 1, FR-002 scenario 2, FR-003 scenario 3, FR-004 scenario 4, FR-005 SC-002 test offline.
- [x] User scenarios cover primary flows — User Story 1 is the single flow (export a score).
- [x] Feature meets measurable outcomes defined in Success Criteria — SC-001..SC-003 map to scenarios 1-4.
- [x] No implementation details leak into specification — Re-read: the spec names no code symbol.

## Notes

- Items marked incomplete require spec updates before `/speckit-clarify` or `/speckit-plan`
