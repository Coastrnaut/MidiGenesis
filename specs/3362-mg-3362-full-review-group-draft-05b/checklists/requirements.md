# Specification Quality Checklist: MG-3362 Control-to-metric sweep with a planted inert control

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) -- Only product names: the command, verdicts, schema and decision 325, plus the Qt-free rule. No source paths. -- **text changed 12-31, to be read again**
- [x] Focused on user value and business needs -- US1 and US2 are about knowing that a control does what it says, which is what the asks want.
- [x] Written for non-technical stakeholders -- Background and stories in plain words. rho is named as Spearman rank correlation. -- **text changed 12-31, to be read again**
- [x] All mandatory sections completed -- Scenarios, Requirements and Success Criteria are all filled in.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -- There are none. The open target choice is named as a needed ruling in Assumptions, not left as a marker. -- **text changed 12-31, to be read again**
- [x] Requirements are testable and unambiguous -- FR-001..006 give the table fields, the design, the verdict rules, the exit codes and byte identity. -- **text changed 12-31, to be read again**
- [x] Success criteria are measurable -- SC-001 verdicts, SC-002 3 of 3 plants, SC-003 byte equality. -- **text changed 12-31, to be read again**
- [x] Success criteria are technology-agnostic (no implementation details) -- The SCs speak of controls, verdicts and runs. -- **text changed 12-31, to be read again**
- [x] All acceptance scenarios are defined -- US1 has 3 and US2 has 3 Given/When/Then scenarios. -- **text changed 12-31, to be read again**
- [x] Edge cases are identified -- Edge Cases: undefined rho, stepped controls, failed cells, no writes. -- **text changed 12-31, to be read again**
- [x] Scope is clearly bounded -- Creativity, the GUI tooltips and a committed report are out (Assumptions). -- **text changed 12-31, to be read again**
- [x] Dependencies and assumptions identified -- MG-2791, MG-653, MG-929 and MG-894 are named; the target-observable ruling is flagged. -- **text changed 12-31, to be read again**

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria -- FR-001/002 to US1, FR-003/004 to US2, FR-005/006 to SC-003 and the decision 325 rule. -- **text changed 12-31, to be read again**
- [x] **text changed 12-31, to be read again** User scenarios cover primary flows -- US1 is the primary sweep; US2 covers the failures.
- [x] Feature meets measurable outcomes defined in Success Criteria -- The SCs are traced through the AC table and the draft rows. -- **text changed 12-31, to be read again**
- [x] No implementation details leak into specification -- Same as the first item. -- **text changed 12-31, to be read again**

## Notes

- Product-facing names (CLI commands, file names, test names, planted fault names, exit codes) are the acceptance surface,
  not implementation details. Each item is judged against spec.md with a note naming the section that meets it.
