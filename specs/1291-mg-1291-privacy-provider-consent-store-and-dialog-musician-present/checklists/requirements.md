# Specification Quality Checklist: MG-1291 Switch disclosure and cloud offer

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) — met: windows, questions and codes a person or log shows; no classes
- [x] Focused on user value and business needs — met: no first send to another recipient unseen, no cloud without a yes
- [x] Written for non-technical stakeholders — met: US1 to US3 describe what the musician sees and what happens after each answer
- [x] All mandatory sections completed — met: all present

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain — met: none in the file
- [x] Requirements are testable and unambiguous — met: FR-001..FR-010; "switch", "local check", "stale" and "exactly one" are defined
- [x] Success criteria are measurable — met: SC-001 zero requests, SC-002 zero or exactly one with 3 of 3 fields, SC-003 both plants
- [x] Success criteria are technology-agnostic (no implementation details) — met: requests, recipients and fields only
- [x] All acceptance scenarios are defined — met: US1 1-3, US2 1-3, US3 1-2
- [x] Edge cases are identified — met: switching back, no grant, uncertain request, declined offer, offline mode, nothing set up, reopen
- [x] Scope is clearly bounded — met: Assumptions: the Claude Code route and the first recipient are out, with the reason
- [x] Dependencies and assumptions identified — met: MG-171, MG-486, MG-585, MG-589, MG-590, MG-179, MG-3588

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria — met: FR-001..004 by US1, FR-005..007 by US2, FR-008 by US3
- [x] User scenarios cover primary flows — met: a switch, a failed local model with yes and with no, the window
- [x] Feature meets measurable outcomes defined in Success Criteria — met: the named tests assert SC-001..003
- [x] No implementation details leak into specification — met: "provider handed out" (FR-008) says who refuses, not how it is built

## Notes

- Product-facing names (commands, test names, diagnostic codes) are not implementation details.
