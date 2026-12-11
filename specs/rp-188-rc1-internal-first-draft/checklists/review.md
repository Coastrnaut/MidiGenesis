# Review Checklist: RC1 internal first draft and review (RP-188)

**Purpose**: Unit tests for the requirements of RP-188 (dispositions, re-check, outcome-blindness)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Are all four review records in the acceptance chain (b139, b133, plus the prior b115 and b118 passes) named with their commits? [Completeness, Spec §Context]
- [x] CHK002 Is the number of rows expected per source review stated (17, 15, 4)? [Completeness, Spec §SC-001, §SC-002]
- [x] CHK003 Are the fields of a disposition row defined (status, location, commit, reason)? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK004 Is the handling of RP-C items whose evidence waits on T6 specified? [Completeness, Spec §Clarifications, §FR-003]
- [x] CHK005 Is the location and name of each deliverable file stated? [Completeness, Spec §Clarifications, plan.md]

## Requirement Clarity

- [x] CHK006 Is "outcome sentence" defined in words that separate it from a process fact (cap, date, run status)? [Clarity, Spec §Context, research.md R4]
- [x] CHK007 Is "RC1 slot" defined with the markers used in each file? [Clarity, Spec §Context, research.md R3]
- [x] CHK008 Is "non-writer" defined by naming the fix records the re-checker must not have written? [Clarity, Spec §FR-005]
- [x] CHK009 Is the scope of "0 unsupported and 0 contradicted claims" bounded to named places? [Clarity, Spec §Clarifications]
- [x] CHK010 Is "with commit" defined, including who commits and how this feature's own edits are named? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK011 Are the status values the same in the spec, the data model and the register requirement? [Consistency, Spec §FR-001, data-model.md]
- [x] CHK012 Do the success criteria match the ledger acceptance text for RP-188 item by item? [Consistency, Spec §SC-001..SC-005]

## Acceptance Criteria Quality

- [x] CHK013 Can every success criterion be checked by a count, a commit lookup or a listed row? [Measurability, Spec §SC]
- [x] CHK014 Is a Given/When/Then scenario given for each user story? [Acceptance Criteria, Spec §User Scenarios]

## Scenario and Edge Case Coverage

- [x] CHK015 Is the case of a defect found during the re-check covered (fix, log, or record open)? [Exception Flow, Spec §FR-009]
- [x] CHK016 Are moved source lines and re-edited places covered? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Is the case of an ambiguous process/outcome sentence resolved conservatively? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Constraints

- [x] CHK018 Are the outcome-blind and holdout rules stated as requirements, not only assumptions? [Constraint, Spec §FR-010]
- [x] CHK019 Is line-ending preservation for each paper file stated measurably? [Non-Functional, Spec §SC-006]
- [x] CHK020 Is the route for engineering needs (handoff note, no code) stated? [Constraint, Spec §FR-011]
- [x] CHK021 Are the dependencies on existing commits stated and checkable? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
