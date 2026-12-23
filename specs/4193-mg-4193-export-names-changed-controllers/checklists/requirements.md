# Specification Quality Checklist: MIDI export never changes a value without saying so

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) (right in the second reading of rechecks/round3-boxes-m.md, 2026-12-23: no function, class or constant name left in spec.md; the file paths are sources; first reading wrong: names of internal functions in Edge Cases)
- [x] Focused on user value and business needs (right, rechecks/round3-boxes-m.md: "a loud part becomes a quiet one without a word")
- [x] Written for non-technical stakeholders (right, rechecks/round3-boxes-m.md: the stories are plain; the list of code places in Edge Cases is not, it is shorter now)
- [x] All mandatory sections completed (right, rechecks/round3-boxes-m.md: all filled)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (right, rechecks/round3-boxes-m.md: none)
- [x] Requirements are testable and unambiguous (right, rechecks/round3-boxes-m.md: every FR gives value, line or list to compare)
- [x] Success criteria are measurable (right, rechecks/round3-boxes-m.md: SC-001 to SC-005 have counts, SHA-256 or planted faults)
- [x] Success criteria are technology-agnostic (no implementation details) (right, rechecks/round3-boxes-m.md: commands and outputs only)
- [x] All acceptance scenarios are defined (right, rechecks/round3-boxes-m.md: US1-US3; the later commands in SC-004, the list in SC-005)
- [x] Edge cases are identified (right, rechecks/round3-boxes-m.md: nine points, among them what was not read)
- [x] Scope is clearly bounded (right, rechecks/round3-boxes-m.md: FR-008, the open places are named in the list and not changed here)
- [x] Dependencies and assumptions identified (right, rechecks/round3-boxes-m.md: Assumptions, MG-4195, MG-4123)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (right, rechecks/round3-boxes-m.md: FR-007 to SC-004, FR-008 to SC-005, the rest to US1-US3)
- [x] User scenarios cover primary flows (right, rechecks/round3-boxes-m.md: export of a bad value, of a velocity, of a valid song)
- [x] Feature meets measurable outcomes defined in Success Criteria (right as a text, no test run judged, rechecks/round3-boxes-m.md: FR-001/002/006 to SC-001, FR-004 to SC-002, FR-007 to SC-004, FR-008 to SC-005; FR-005 has its number itself)
- [x] No implementation details leak into specification (right in the second reading of rechecks/round3-boxes-m.md, 2026-12-23: as the first box; first reading wrong: as the first box)

## Notes

- Boxes are left open for a reader who did not write the spec (lead's rule, 2026-12-22).
