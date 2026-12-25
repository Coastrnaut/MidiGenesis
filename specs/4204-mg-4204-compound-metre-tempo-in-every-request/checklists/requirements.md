# Specification Quality Checklist: a song asked for in a compound metre plays at the asked speed

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) (outside reader, gate 4c review 2026-12-25: met: requirements name commands, request lines, codes and file names the person sees; no code structure)
- [x] Focused on user value and business needs (outside reader, gate 4c review 2026-12-25: met: each story says what the person gets (the asked speed, unchanged approved plans, a remark))
- [x] Written for non-technical stakeholders (outside reader, gate 4c review 2026-12-25: met: the fault and the felt/counted tempo are explained in plain words)
- [x] All mandatory sections completed (outside reader, gate 4c review 2026-12-25: met)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (outside reader, gate 4c review 2026-12-25: met: none)
- [x] Requirements are testable and unambiguous (outside reader, gate 4c review 2026-12-25: met: FR-002 gives the line word for word with its rounding; FR-007, FR-009, FR-011 give codes and conditions)
- [x] Success criteria are measurable (outside reader, gate 4c review 2026-12-25: met: SC-001..SC-004 are counts, hashes and exact remark outcomes)
- [x] Success criteria are technology-agnostic (no implementation details) (outside reader, gate 4c review 2026-12-25: met)
- [x] All acceptance scenarios are defined (outside reader, gate 4c review 2026-12-25: met: US1 3, US2 5, US3 4 scenarios)
- [x] Edge cases are identified (outside reader, gate 4c review 2026-12-25: met: triplets in 4/4, later tempo changes, no request, ambiguous request, 9/8, hand-edited pools, older programs, archived songs)
- [x] Scope is clearly bounded (outside reader, gate 4c review 2026-12-25: met: Out of Scope and Assumptions (no sheet change, no 9/8, no TEMPO correction))
- [x] Dependencies and assumptions identified (outside reader, gate 4c review 2026-12-25: met: Assumptions)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (outside reader, gate 4c review 2026-12-25: met: Assumptions trace AC-1..AC-4 to the stories and FR-001..FR-012; FR-013..FR-016 are byte and no-send rules checked by the tests)
- [x] User scenarios cover primary flows (outside reader, gate 4c review 2026-12-25: met: new briefs, old pools and plans, posting replies)
- [x] Feature meets measurable outcomes defined in Success Criteria (outside reader, gate 4c review 2026-12-25: met: cli.factory_compound_tempo, core.factory_brief, core.factory_prompt, cli.factory_prompt and cli.factory_post passed in gate 4c; FR-015's text is in docs/cli/README.md:762, :2906 and :4141)
- [x] No implementation details leak into specification (outside reader, gate 4c review 2026-12-25: met: as the first item)

## Notes

- Boxes stay open until a reader other than the author has judged each one.
