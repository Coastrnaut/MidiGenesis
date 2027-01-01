# Specification Quality Checklist: Looking at an open song file never makes the program lose its locks on it

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) (the Inventory names file:line by design: FR-007 asks for the list; product-facing test names are allowed)
- [x] Focused on user value and business needs (a save that is reported saved is kept)
- [x] Written for non-technical stakeholders
- [x] All mandatory sections completed

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain
- [x] Requirements are testable and unambiguous
- [x] Success criteria are measurable
- [x] Success criteria are technology-agnostic (no implementation details)
- [x] All acceptance scenarios are defined
- [x] Edge cases are identified
- [x] Scope is clearly bounded (the archive asset case and the project lock probe named and left out)
- [x] Dependencies and assumptions identified

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria
- [x] User scenarios cover primary flows
- [ ] Feature meets measurable outcomes defined in Success Criteria (opened again 2026-12-31, closeout/reads-low-18.md section 7: ticked too early. SC-001 and SC-005 on macOS wait for a macos-ci run with the mend c4866285c7 (T013). SC-006 isn't met either: the Inventory lacks the copy in `readsAsNoSong`, src/workspace_qt/project_lock.cpp:415, which MG-4856 added on 2026-12-25)
- [x] No implementation details leak into specification

## Notes

- Reviewed item by item on 2026-12-22; all passed then. One box was opened again on 2026-12-31, see there.
