# Reports Checklist: MG-3811

**Purpose**: requirements quality: nothing sealed or paid starts, no partial set reads as full, other outputs unchanged
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement well written; it says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 Is it defined which entries of a full set are skipped, and by what record? [Completeness, Spec §FR-001, §Assumptions]
- [x] CHK002 Is a reason defined for every kind of skipped entry? [Completeness, Spec §FR-002, §FR-004]
- [x] CHK003 Are all reports that carry the numbers named? [Completeness, Spec §FR-006]
- [x] CHK004 Is the treatment of older results defined for the run, the resumed run, the reproduction and the release? [Completeness, Spec §FR-004, §FR-005, §FR-007, §FR-008]

## Requirement Clarity

- [x] CHK005 Is the difference between a full set and a named entry unambiguous? [Clarity, Spec §FR-003]
- [x] CHK006 Is it stated what the outcome word `complete` means beside a skipped list? [Ambiguity, Spec §Clarifications]
- [x] CHK007 Is it stated when the coverage is present and when it is not? [Clarity, Spec §Clarifications]
- [x] CHK008 Do the numbers have a defined sum? [Measurability, Spec §SC-004]

## Requirement Consistency

- [x] CHK009 Do FR-004 and the unchanged treatment of cost classes agree? [Conflict, Spec §FR-004, §Clarifications]
- [x] CHK010 Do FR-009 and the added coverage agree? [Consistency, Spec §FR-009]
- [x] CHK011 Is the replaced part of MG-2084 AC-1 named, and the kept part? [Consistency, Spec §Input]

## Scenario and Edge Case Coverage

- [x] CHK012 Are an entry that is sealed and paid, a set in which all are skipped, and a failed self-check covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is a dependency through a second entry covered? [Coverage, Spec §US3]
- [x] CHK014 Is the missing sealed list covered for the full set? [Exception Flow, Spec §Edge Cases]
- [x] CHK015 Is the dry run covered? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK016 Is it excluded that an option starts a skipped entry? [Security, Spec §FR-010]
- [x] CHK017 Is it stated that tests use planted roots and that E43 and E63 never run? [Security, Spec §Assumptions]

## Dependencies and Assumptions

- [x] CHK018 Are the effects on statistics, tables and E26 stated? [Assumption, Spec §Assumptions, §Clarifications]

## Review

Reviewed 2026-12-21 against spec, plan, data model and contract. CHK009 failed at first: FR-004 spoke of every skipped
entry, which includes cost classes, while the clarification keeps `blocked_by` for those. FR-004 now names sealed and
paid entries. All others were met as written.
