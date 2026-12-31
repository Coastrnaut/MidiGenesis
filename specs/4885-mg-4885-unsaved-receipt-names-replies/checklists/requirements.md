# Specification Quality Checklist: After a crash before the receipt, name the kept replies and the cost of a rerun

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-25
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

- The "Facts" section cites source lines as evidence of today's behaviour, as the project's specs do; the requirements name only
  product-facing files (reply.txt, reply-N.txt, recovery.json) and commands (factory rerun, factory status), which CLAUDE.md counts
  as product names, not implementation details.
- The words are MG-4725's owner-pending defaults; the owner's answer replaces them in one place (FR-005).
- 2026-12-25, after the outside judge: all 16 items reopened and read again against the repaired spec (the first ticks were made
  in the commit that wrote the spec). Repaired before ticking: "may be incomplete" (MG-4725 0df7e2e60d), the unmatched sentence for
  a refused receipt (FR-007, US1-5), file names only (FR-008), old notes (Edge Cases), and which words win (Words, Dependencies).
