# Specification Quality Checklist: Synchronised-folder warning on open, once per song (MG-1315)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) — product names only (menu action, test names, warning codes)
- [x] Focused on user value and business needs — protects a live song and keeps the warning meaningful
- [x] Written for non-technical stakeholders — Terms section
- [x] All mandatory sections completed

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain
- [x] Requirements are testable and unambiguous — FR-001..009
- [x] Success criteria are measurable — SC-001..004 counts
- [x] Success criteria are technology-agnostic (no implementation details)
- [x] All acceptance scenarios are defined — Story 1 scenarios 1-8
- [x] Edge cases are identified — spellings, both kinds, failed open, partial names, renamed action
- [x] Scope is clearly bounded — Reading: song workspaces only, classic .mgproj out, advice only
- [x] Dependencies and assumptions identified — Assumptions

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria
- [x] User scenarios cover primary flows — repeat open, different song, local, share, classic, planted, new session
- [ ] Feature meets measurable outcomes defined in Success Criteria (opened again 2026-12-31: it was ticked without a source, and SC-003 needs the planted repeated warning, which has not run)
- [x] No implementation details leak into specification

## Notes

- All items pass on the first validation pass.
