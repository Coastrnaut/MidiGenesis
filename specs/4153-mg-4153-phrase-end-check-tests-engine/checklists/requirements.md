# Specification Quality Checklist: The phrase-end check tests the engine itself

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Boxes are left open for a reader who did not write the spec (lead rule 2026-12-22).

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) (outside reader, gate 4c review 2026-12-25: met: requirements and criteria name behaviour; source lines appear only in the background section "The fault", test names are product-facing)
- [x] Focused on user value and business needs (outside reader, gate 4c review 2026-12-25: met: both P1 stories state the maintainer's risk (an untested rule that could be removed with every check green))
- [x] Written for non-technical stakeholders (outside reader, gate 4c review 2026-12-25: met: terms are defined in plain words (Key Entities: phrase end, cadence chord, closed end))
- [x] All mandatory sections completed (outside reader, gate 4c review 2026-12-25: met: scenarios, requirements, entities, success criteria and assumptions are present)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (outside reader, gate 4c review 2026-12-25: met: none in spec.md; the open MG-4442 question is named, not a marker)
- [x] Requirements are testable and unambiguous (outside reader, gate 4c review 2026-12-25: met: FR-002 gives the closed-end rule exactly; FR-004, FR-007, FR-008 give counts)
- [x] Success criteria are measurable (outside reader, gate 4c review 2026-12-25: met: SC-001..SC-006 are counts out of fixed totals)
- [x] Success criteria are technology-agnostic (no implementation details) (outside reader, gate 4c review 2026-12-25: met: counts of engines, ends and seeds)
- [x] All acceptance scenarios are defined (outside reader, gate 4c review 2026-12-25: met: US1 2, US2 2, US3 4 Given/When/Then scenarios)
- [x] Edge cases are identified (outside reader, gate 4c review 2026-12-25: met: no note in the cadence chord, undeclared ends, register folding, captured facts)
- [x] Scope is clearly bounded (outside reader, gate 4c review 2026-12-25: met: FR-006 and SC-006 (no product change), the eight engines named in Assumptions)
- [x] Dependencies and assumptions identified (outside reader, gate 4c review 2026-12-25: met: MG-2714's tests, MG-4442 and the lead ruling are named)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (outside reader, gate 4c review 2026-12-25: met: FR-001..FR-004 in US1/US2, FR-005 in US2 AS2, FR-007/FR-008 in US3)
- [x] User scenarios cover primary flows (outside reader, gate 4c review 2026-12-25: met: direct run, planted run, ignoring engine, half cadence and short last bar)
- [ ] Feature meets measurable outcomes defined in Success Criteria (outside reader, gate 4c review 2026-12-25: not met: SC-005 records "AC-1 not met", six engines leave half-bar ends open, and SC-001 waits on the MG-4442 ruling; the five core.mg4153_phrase_end_engine tests pass in gate 4c because they pin those open ends)
- [x] No implementation details leak into specification (outside reader, gate 4c review 2026-12-25: met: as the first item; the wrapper and test ids are named only in Clarifications and plan)

## Notes

- Items marked incomplete require spec updates before `/speckit-clarify` or `/speckit-plan`
