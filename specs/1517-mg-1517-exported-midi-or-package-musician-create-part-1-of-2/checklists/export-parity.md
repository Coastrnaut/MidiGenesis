# Export Parity Requirements Checklist: MG-1517

**Purpose**: Requirements quality of the studio/CLI production export parity and the report lines
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it says nothing about the implementation.
Reviewed by the feature agent on 2026-12-18 (autonomous run); unmet items were fixed in the spec before ticking.

## Requirement Completeness

- [x] CHK001 - Is the set of dialog items that counts as "production MIDI" stated? [Completeness, Spec §Clarifications, Assumptions]
- [x] CHK002 - Are the exact files of the production folder listed? [Completeness, Spec §Key Entities, contracts/report-lines.md]
- [x] CHK003 - Is the reference command line (flags and name) for the comparison defined? [Completeness, Spec §Clarifications]
- [x] CHK004 - Is it stated which plain-bundle files must not appear? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is "the same report" defined as exact lines in a fixed order rather than a summary? [Clarity, Spec §FR-003, §Edge Cases]
- [x] CHK006 - Is "the same files" defined as same relative names and same bytes? [Clarity, Spec §FR-004, §SC-001]
- [x] CHK007 - Is the place where the studio shows the lines specified? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK008 - Do FR-003 and the contract give the same head line and line kinds? [Consistency, Spec §FR-003, contracts/report-lines.md]
- [x] CHK009 - Is the carried MG-1786 AC-2 consistent with FR-004 (file for file, tempo map track)? [Consistency, Spec §Input, §US1-4]

## Acceptance Criteria Quality

- [x] CHK010 - Do the success criteria give countable outcomes (100% files, equal lines, zero bundle files)? [Measurability, Spec §SC-001..003]
- [x] CHK011 - Does the test requirement exclude a trivially empty report? [Measurability, Spec §FR-006, §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are partial item choices covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Are the cancel and failure paths defined, including that no report is shown? [Coverage, Exception Flow, Spec §Edge Cases]
- [x] CHK014 - Is the empty-report case defined? [Edge Case, Spec §US1-3]

## Non-Functional, Dependencies and Assumptions

- [x] CHK015 - Is the Qt-free core constraint stated for the shared report text? [Constraint, plan.md §Constraints]
- [x] CHK016 - Is the assumption that the dialog adds no file of its own documented? [Assumption, Spec §Assumptions]
- [x] CHK017 - Are audio previews and section clips explicitly out of scope of the comparison? [Scope, Spec §Clarifications]

## Notes

- Fixed during review: failure path and exact-order comparison added to Edge Cases (CHK005, CHK013).
