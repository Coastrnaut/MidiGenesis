# Specification Quality Checklist: Files that guard money or an approval are never guessed

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) (source places only in the Background, as facts; file names, commands and refusal codes are product-facing)
- [x] Focused on user value and business needs (limits and approvals that the person set)
- [x] Written for non-technical stakeholders (plain English)
- [x] All mandatory sections completed

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain
- [x] Requirements are testable and unambiguous (FR-001 defines the four states; FR-005, FR-007 list what counts as an earlier use)
- [x] Success criteria are measurable
- [x] Success criteria are technology-agnostic (no implementation details)
- [x] All acceptance scenarios are defined (three stories; US3 moved to MG-4776)
- [x] Edge cases are identified (first start, torn line, failed decision, a file that comes back)
- [x] Scope is clearly bounded (MG-4852, MG-4874 and MG-4321 are named)
- [x] Dependencies and assumptions identified

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (FR-001..004: all stories; FR-005, 006: US2; FR-007..009, 018: US1; FR-010, 011: withdrawn; FR-012..016, 019..021: US4; FR-017: SC-005)
- [x] User scenarios cover primary flows
- [x] Feature meets measurable outcomes defined in Success Criteria (as specified; proven at implement)
- [x] No implementation details leak into specification

## Notes

- 2026-12-26: all boxes are open again; the builder had ticked them. An outside reader judges them against the spec of this date.
- 2026-12-26: 13 ticks come from the outside reading C:/GIT/MidiGenesis-tmp/judge-4833-g9.md, section 4, of c374a0c594. Open: "All
  acceptance scenarios" (met there, but scenarios 11 and 12 of US4 came after it), "All functional requirements have clear acceptance
  criteria" and "Feature meets measurable outcomes" (not met there).
- 2026-12-26: the first two of these three are ticked from the second reading in the same report ("Second reading", section 4), of
  277d3cae60. "Feature meets measurable outcomes" stays open until the plants have run.
- 2026-12-26: "Feature meets measurable outcomes" is ticked from the last look in the same report ("Last look for gate 9", section 2), of
  38fd7a4184: met once SC-005 names the lines added to older tests.
- 2026-12-26: that tick came one step early. The same report, section "38fd7a4184..65e667fe76", found SC-005's last sentence untrue at
  65e667fe76. SC-005 now names every older check that changed, from a comparison of the tests at the branch's base and at each merged
  branch with its tip. The lead kept the tick on that condition; the reader hasn't read the new text yet.
