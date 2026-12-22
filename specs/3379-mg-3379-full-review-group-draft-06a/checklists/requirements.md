# Specification Quality Checklist: MG-3379 Metric value unknown with reason and eligible count, never zero

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -- Fixed: the test file paths moved out of Assumptions into the plan. Only product names remain (command, flag, codes, decision 325).
- [x] Focused on user value and business needs -- US1..US3 keep a missing measurement from reading as a bad result, which is the asks' shared point.
- [x] Written for non-technical stakeholders -- Plain words: "how many events the measure could use" explains eligible.
- [x] All mandatory sections completed -- Scenarios, Requirements and Success Criteria are all filled in.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -- There are none. The no-lead meaning change is named as a needed ruling in Assumptions.
- [x] Requirements are testable and unambiguous -- FR-001..007 name the fields, codes, the eligible-0 rule, the screen fields and byte identity.
- [x] Success criteria are measurable -- SC-001 0 rows, SC-002 one of each, SC-003 2 of 2, SC-004 null and unchanged bytes.
- [x] Success criteria are technology-agnostic (no implementation details) -- The SCs speak of fixtures, rows and outputs.
- [x] All acceptance scenarios are defined -- US1 5, US2 3, US3 1 Given/When/Then scenarios.
- [x] Edge cases are identified -- Edge Cases: not_counted, seed means, default output unchanged.
- [x] Scope is clearly bounded -- Comparisons are 06b; album views MG-3379c; other families MG-3379b; GUI MG-3379d.
- [x] Dependencies and assumptions identified -- MG-667, MG-3527, MG-3519, MG-617 named; the CHART ruling and the screen output change recorded.

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -- FR-001..003 to US1, FR-004 to US1 s5, FR-005 to US2, FR-006 to US3, FR-007 to SC-004.
- [x] User scenarios cover primary flows -- US1 is the detailed view; US2 and US3 cover key evidence and overlap.
- [x] Feature meets measurable outcomes defined in Success Criteria -- The AC table traces all eight asks to scenarios or the named split.
- [x] No implementation details leak into specification -- Same as the first item.

## Notes

- Product-facing names (CLI commands, file names, test names, planted fault names, exit codes) are the acceptance surface,
  not implementation details. Each item is judged against spec.md with a note naming the section that meets it.
