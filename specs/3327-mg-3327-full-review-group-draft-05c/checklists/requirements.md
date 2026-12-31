# Specification Quality Checklist: MG-3327 Preview outcomes: identical, changed, unavailable, silent

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [ ] No implementation details (languages, frameworks, APIs) -- Fixed: the Assumptions line no longer names the compose report. Only product names remain (command, labels, schema, decision 325). -- **text changed 12-31, to be read again**
- [x] Focused on user value and business needs -- US1 and US2 are about a chooser that does not mislead the person picking a preview.
- [ ] Written for non-technical stakeholders -- Plain words; "fallback" is explained in US1 scenario 6. -- **text changed 12-31, to be read again**
- [x] All mandatory sections completed -- Scenarios, Requirements and Success Criteria are all filled in.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -- There are none.
- [ ] Requirements are testable and unambiguous -- FR-001..006 give input limits, label rules, the note key, the summary and the exit codes. -- **text changed 12-31, to be read again**
- [x] Success criteria are measurable -- SC-001 5 of 5, SC-002 2 of 2, SC-003 byte equality.
- [x] Success criteria are technology-agnostic (no implementation details) -- The SCs speak of labels, fixtures and runs.
- [ ] All acceptance scenarios are defined -- US1 has 6 and US2 has 3 Given/When/Then scenarios. -- **text changed 12-31, to be read again**
- [ ] Edge cases are identified -- Edge Cases: unavailable reference, length, other sounding layers, no writes, per-bar out. -- **text changed 12-31, to be read again**
- [x] Scope is clearly bounded -- Per-bar detail is MG-3331; the GUI chooser is MG-3327b.
- [ ] Dependencies and assumptions identified -- MG-3335 and MG-3331 sharing is named; the planted failing engine is assumed. -- **text changed 12-31, to be read again**

## Feature Readiness

- [ ] All functional requirements have clear acceptance criteria -- FR-001/002 to US1, FR-003 to US1 s4, FR-004 to US1 s6, FR-005 to US1 s5 and US2 s3, FR-006 to SC-003. -- **text changed 12-31, to be read again**
- [ ] **text changed 12-31, to be read again** User scenarios cover primary flows -- US1 is the labelling flow; US2 covers silence and unchanged.
- [x] Feature meets measurable outcomes defined in Success Criteria -- The AC table traces every ask to scenarios, and the SCs count them.
- [ ] No implementation details leak into specification -- Same as the first item. -- **text changed 12-31, to be read again**

## Notes

- Product-facing names (CLI commands, file names, test names, planted fault names, exit codes) are the acceptance surface,
  not implementation details. Each item is judged against spec.md with a note naming the section that meets it.
