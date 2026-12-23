# Specification Quality Checklist: MG-3337 Pre-export warning of events at risk

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -- Fixed: the source path is gone from Assumptions. Only product names remain (commands, kinds, schema), plus the Qt-free rule, which CLAUDE.md allows.
- [x] Focused on user value and business needs -- US1-US3 start from the musician who is about to export.
- [x] Written for non-technical stakeholders -- Background and the stories are in plain words. The field names are in FR-001 only.
- [x] All mandatory sections completed -- User Scenarios, Requirements and Success Criteria are all filled in.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -- There are none. The voice meaning is set in Assumptions.
- [x] Requirements are testable and unambiguous -- FR-001..007 each name the fields, kinds, order or byte rule to check.
- [x] Success criteria are measurable -- SC-001..003 are counts (4 of 4, 3 rows, byte equality).
- [x] Success criteria are technology-agnostic (no implementation details) -- The SCs speak of fixtures, items and bytes, with no code.
- [x] All acceptance scenarios are defined -- US1 has 4, US2 has 3 and US3 has 2 Given/When/Then scenarios.
- [x] Edge cases are identified -- Edge Cases: no notes, no single place, unknown format, missing branch, locks.
- [x] Scope is clearly bounded -- Assumptions keep the GUI out (MG-3337b), and Background names what is reused.
- [x] Dependencies and assumptions identified -- Background names MG-3334, MG-1529, MG-2117 and MG-1267/1268; Assumptions gives the split.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -- FR-001..003 map to US1, FR-004 to US2, FR-006 to US3 scenario 2, FR-005 and FR-007 to the SCs.
- [x] User scenarios cover primary flows -- Primary flow US1, summary and clean result US2, destination US3.
- [x] Feature meets measurable outcomes defined in Success Criteria -- SC-001..003 are traced through the AC table and the draft rows.
- [x] No implementation details leak into specification -- Same as the first item: no source paths or internal names after the fix.

## Notes

- Product-facing names (CLI commands, file names, test names, planted fault names, exit codes) are the acceptance surface,
  not implementation details. Each item is judged against spec.md with a note naming the section that meets it.
