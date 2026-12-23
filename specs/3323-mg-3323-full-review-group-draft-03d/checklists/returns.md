# Returns Checklist: MG-3323 Hook and theme return realised

**Purpose**: Requirements quality for the return entries of the recurrence report
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is the rule for "found" (what counts as a later place, which place is first) stated? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK002 - Are all four summary forms written out (found, not found with types, whole song, not checked)? [Completeness, Spec §FR-003, §FR-004, Edge Cases]
- [x] CHK003 - Is the order of the entries (themes, then hook) and when the hook has none stated? [Completeness, Spec §FR-001, Edge Cases]

## Requirement Clarity

- [x] CHK004 - Are bars defined as 1-based, unique, ascending, with ranges per run of consecutive bars? [Clarity, Spec §FR-003]
- [x] CHK005 - Is "sections searched" defined (every section, by type, once each, song order)? [Clarity, Spec §FR-004, Clarifications]

## Scenario Coverage

- [x] CHK006 - Are the draft's passing and failing fixtures (17-18 located; "not found" rejected; label "realised" rejected) each a scenario? [Coverage, Spec US1, US2]
- [x] CHK007 - Is the tags-removed case covered, so tags are neither needed nor sufficient? [Coverage, Spec US1-2, §FR-005]
- [x] CHK008 - Are songs without sections and uncheckable themes covered? [Edge Case]

## Consistency and Constraints

- [x] CHK009 - Is it stated that every existing report field keeps its value and the schema name stays? [Consistency, Spec §FR-006, Assumptions]
- [x] CHK010 - Are read-only and no-send stated? [Constraint, Spec §FR-007]
- [x] CHK011 - Is the golden and catalogue-reference impact stated? [Assumption, plan.md Constitution Check]

## Notes

- `/speckit-implement` reads this state; it does not change markers.
