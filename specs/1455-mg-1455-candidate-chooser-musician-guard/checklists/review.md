# Requirements Review Checklist: MG-1455 Quarantined candidates in the diagnostics inbox

**Purpose**: Unit tests for the requirements of the diagnostics list and its refusal
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Is it defined which results enter the diagnostics list and which do not? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK002 Are the fields of a diagnostics entry listed in full? [Completeness, Spec §FR-002]
- [x] CHK003 Is the bar rule defined for added, removed and changed notes and for failures with no position? [Completeness, Spec §FR-003, §Clarifications]

## Requirement Clarity

- [x] CHK004 Is "not approvable" stated for every decision (approve, revise, reject)? [Clarity, Spec §FR-004]
- [x] CHK005 Is it clear that bars are counted from 1 and never guessed? [Clarity, Spec §FR-003, Scenario 3]

## Requirement Consistency

- [x] CHK006 Is the old-record behaviour (no bar, code as text) consistent between Edge Cases and FR-005? [Consistency]
- [x] CHK007 Is the superseded case consistent with "never approvable"? [Consistency, Spec §Edge Cases, §FR-004]

## Acceptance Criteria Quality

- [x] CHK008 Are the success criteria countable, with the planted fault (quarantine step skipped) named? [Measurability, Spec §SC-001..003, Scenario 4]

## Scenario and Edge Coverage

- [x] CHK009 Are many failures (truncation), unreadable sessions and mock results covered? [Coverage, Spec §Edge Cases]

## Non-Functional and Safety

- [x] CHK010 Is it stated that no model text is shown and no provider is called? [Safety, Spec §FR-002, §FR-006]
- [x] CHK011 Is the studio display marked as a split for the studio window slot? [Scope, Spec §Assumptions]

## Notes

- Review fix: the old-record edge case now states the failure code is shown as its text (it said only "no bar").
- `/speckit-implement` reads checklist state but does not modify markers.
