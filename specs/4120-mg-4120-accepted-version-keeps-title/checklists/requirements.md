# Specification Quality Checklist: Accepting or merging keeps the title (MG-4120)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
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

- Product-facing names (`title`, `metre`, `taken`, `left_out`, the reasons `both_changed`, `outside_scope`,
  `metre_not_merged`, MCP `song.merge`/`song.promote`) are the merge report's contract, not implementation details.
- Each FR maps to a story: FR-001/FR-005 Story 1, FR-002 Story 2, FR-003 Story 3, FR-004 Story 1 scenario 2 and the doors,
  FR-006 Story 5; Story 4 is the test gap G2 of the re-check (AC-4). AC-1..AC-5 map to Stories 1, 2, 3, 4, 5.
- Scope: the title and, for empty songs only, the metre; other song-wide parts stay as MG-3563 and MG-4159 leave them.
