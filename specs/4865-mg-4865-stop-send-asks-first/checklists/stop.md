# Stop Checklist: The studio says what became of a stopped paid call

**Purpose**: Requirements quality for what is said and kept about a call
**Created**: 2026-12-25 (items follow the spec rewritten after ruling 324; no box had been judged before)
**Feature**: [spec.md](../spec.md)

**Ownership**: an outside judge ticks these boxes; `[x]` means that the requirement is written well enough, not that the work is done.

## Requirement Completeness

- [x] CHK001 Is it specified what is kept of a stopped send (outcome, call number, saved file)? [Completeness, Spec §FR-001, §FR-004]
- [x] CHK002 Are the places named in which the words appear? [Completeness, Spec §US1.1, §SC-001]
- [x] CHK003 Are new visible words listed for the owner? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK004 Is it clear which saved file is named when there are two? [Clarity, Spec §Clarifications]
- [x] CHK005 Is the order of "had been sent" and "nothing will be resent" defined? [Clarity, Spec §FR-003]
- [x] CHK006 Is it defined what is said when the studio doesn't know whether a request went out? [Clarity, Spec §Clarifications, §FR-002]

## Requirement Consistency

- [x] CHK007 Is the border to MG-4936 (window, Stop, end of the studio) the same in both specs? [Consistency, Spec §Background, §Assumptions]
- [x] CHK008 Is it stated that the consent text doesn't change? [Consistency, Spec §FR-005]

## Scenario and Edge Case Coverage

- [x] CHK009 Is the case covered in which nothing had been sent? [Coverage, Spec §US2.1]
- [x] CHK010 Is the cancelled Claude API request covered? [Coverage, Spec §US3.1]
- [x] CHK011 Is a complete answer covered that could not be saved? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is a refused start kept apart from a cancelled one? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria and Dependencies

- [x] CHK013 Can each success criterion be measured? [Measurability, Spec §SC-001 to §SC-003]
- [x] CHK014 Are the neighbouring features and their borders named? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these boxes and never changes them.
