# Time Stop Requirements Checklist: A time stop keeps the finished work and lists the rest

**Purpose**: Unit tests for the requirements of MG-1631 (kept work, remaining-work reporting, no change without a
limit, command-line contract, test oracles)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Kept work

- [x] CHK001 - Is "kept" defined as present on the compose's draft branch, for every part written before the stop? [Clarity, Spec §FR-002]
- [x] CHK002 - Is the moment of the check (before a part starts, not inside it) specified? [Clarity, Spec §Clarifications]
- [x] CHK003 - Is "complete section" defined in terms of parts and their outcomes? [Clarity, Spec §FR-003, §Assumptions]
- [x] CHK004 - Is the case "no section complete" specified with what is still kept? [Edge Case, Spec §US1 scenario 3]

## Remaining-work reporting

- [x] CHK005 - Are the fields of a remaining part (section, part, bars, stage) listed? [Completeness, Spec §FR-003]
- [x] CHK006 - Is the separation of the remaining list from the limit message stated and measurable? [Measurability, Spec §FR-004, §SC-003]
- [x] CHK007 - Is it specified how parts with other outcomes (failed, conflict) are counted, so nothing is counted twice? [Consistency, Spec §Edge Cases, §SC-002]
- [x] CHK008 - Is the review stage's behaviour after a stop, and how it is reported, specified? [Completeness, Spec §FR-005]

## No change without a limit

- [x] CHK009 - Is byte-identity of the result without a limit (or with an unreached one) required? [Measurability, Spec §FR-007, §SC-005]
- [x] CHK010 - Is it stated that main never changes, with a measurable criterion? [Completeness, Spec §FR-006, §SC-004]

## Command-line contract

- [x] CHK011 - Are the accepted range and unit of the time limit and the refusal of other values specified? [Completeness, Spec §FR-008, §US2]
- [x] CHK012 - Is the exit code after a time stop specified? [Clarity, Spec §Clarifications]
- [x] CHK013 - Is the scope boundary for the assistant tool stated with its reason? [Scope, Spec §Assumptions]

## Oracles and traceability

- [x] CHK014 - Does each acceptance scenario map to a success criterion? [Traceability, Spec §SC-001..005]
- [x] CHK015 - Is the ledger test name stated? [Traceability, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
