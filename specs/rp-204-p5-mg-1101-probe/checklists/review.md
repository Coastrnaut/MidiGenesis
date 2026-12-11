# Review Checklist: P5 and MG-1101 probe protocol check (RP-204)

**Purpose**: Unit tests for the requirements text (outcome-blindness, traceability of verdicts, lane rules)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item; it says nothing about implementation. Evaluated by
the research agent at the research lead's request (autonomous run); fixes made to the spec are noted.

## Requirement Completeness

- [x] CHK001 Is every CR-24 condition (protocol sha, funding line, no-send test, label, grep receipt) covered by its own requirement? [Completeness, Spec §FR-001..FR-006]
- [x] CHK002 Is the source of the "first P5 send" time defined without research opening the run log? [Gap, Spec §FR-002] (fixed: lead's report or committed record)
- [x] CHK003 Are the lane rules the record must cite from the protocol listed? [Gap, Spec §FR-010] (fixed: FR-010 added)
- [x] CHK004 Is the handling of lead-owned changes (handoff note, never an edit) specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 Is "passing no-send test" defined in objective terms? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK006 Is "P5 value" defined, with what is excluded? [Clarity, Spec §FR-006]
- [x] CHK007 Are "RC1 text" and "study text" defined as named files? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK008 Is the GO responsibility consistent (record gives verdicts; the research lead rules) across FR-007 and Clarifications? [Consistency]
- [x] CHK009 Is the MG-1101 "not run" treatment consistent between the edge cases and FR-003? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 Can SC-001..SC-004 be checked by a reader with only paths, commits and hashes? [Measurability, Spec §SC]
- [x] CHK011 Is the timing of the grep receipt (pre-receipt and final receipt) stated? [Clarity, Spec §FR-006] (fixed)

## Scenario and Edge Case Coverage

- [x] CHK012 Are failing or multiple test logs addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is driver change after the check addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is "P5 not yet ended" addressed? [Edge Case, Spec §Edge Cases]

## Outcome-blindness and Safety

- [x] CHK015 Are the forbidden reads (run folders, cells, index, run-log result fields, rulings file, holdout) all named? [Coverage, Spec §FR-009] (fixed: holdout added)
- [x] CHK016 Is it stated that no build, binary, token, ctest or send is used? [Completeness, Plan §Technical Context]

## Notes

- 16/16 ticked after the three spec fixes above.
