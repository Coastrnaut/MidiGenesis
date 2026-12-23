# Import Report Requirements Quality Checklist: MG-1607

**Purpose**: Unit tests for the requirements of the import report feature
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is every ledger acceptance line (AC-1..AC-8) mapped to a story, with the merged ones named? [Completeness, Spec §US1-US6]
- [x] CHK002 - Is the list of event kinds in the report closed (all kinds named)? [Completeness, Spec §US2]
- [x] CHK003 - Is the list of limit refusals that change enumerated? [Completeness, Spec §FR-006]
- [x] CHK004 - Are the surfaces of the report and of the notation note named? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "zip" defined by a detectable property (the signature), independent of the extension? [Clarity, Spec §FR-001]
- [x] CHK006 - Is "duplicate controller event" defined? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the cap on listed places quantified? [Clarity, Spec §FR-002]
- [x] CHK008 - Is the source wording of each notation value defined? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK009 - Is "folded" consistent between FR-002 and the Assumptions (no folding today)? [Consistency, Spec §Assumptions]
- [x] CHK010 - Are the fail texts of the ledger (e.g. "kinds merged into one number", "clamped silently") each caught by a scenario? [Traceability]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..SC-006 countable? [Measurability, Spec §SC]

## Scenario and Edge Coverage

- [x] CHK012 - Are an empty zip, a kind with nothing dropped, and an unknown actual value covered? [Coverage, Spec §Edge Cases]

## Non-Functional and Dependencies

- [x] CHK013 - Is it stated that the song made is unchanged and stored projects replay unchanged? [Assumption, Spec §FR-003, §FR-008]
- [x] CHK014 - Is the split of a feature over 3 h stated with part boundaries? [Dependency, Gap]

## Notes

- Review 2026-12-22: 14/14 ticked. Fixes: ledger AC map added to Background (CHK001); closed kind list in US2 matching data-model.md, SC-002 reworded (CHK002, CHK011); split stated in Assumptions (CHK014); quickstart area regex uses registered names. Others met as written.
- `/speckit-implement` reads checklist state but does not change markers.
