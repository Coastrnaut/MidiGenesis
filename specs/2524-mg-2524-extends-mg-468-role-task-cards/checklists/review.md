# Requirements Review Checklist: MG-2524 Extends MG-468 Role task cards

**Purpose**: Unit tests for the requirements of per-task result degradation and the grouped task view
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Is it specified which read failures degrade to a row and which still fail the whole load? [Completeness, Spec §FR-001, §FR-004, §Clarifications]
- [x] CHK002 Are the contents of the unreadable-result row (reason code, record identity) specified? [Completeness, Spec §FR-002]
- [x] CHK003 Are group headings, order and counts all specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK004 Is "done" defined by a stored state? [Clarity, Spec §Clarifications, §Assumptions]
- [x] CHK005 Is the section a task belongs to defined for regions spanning sections and for repeated labels? [Clarity, Spec §FR-007, §Edge Cases]

## Requirement Consistency

- [x] CHK006 Is "last result" for a task with a newer unreadable result consistent between the scenario and FR-002 (marked unreadable, no silent fallback)? [Consistency, Spec §US1 scenario 2, §FR-002]
- [x] CHK007 Are readable cards required to be identical to MG-468's output, consistent with the "only reads" dependency note? [Consistency, Spec §FR-003, §FR-005]

## Acceptance Criteria Quality

- [x] CHK008 Do the success criteria name measurable outcomes and the planted faults for both tests? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Coverage

- [x] CHK009 Are the empty-session and all-unreadable cases specified? [Coverage, Spec §US2 scenario 3, §Edge Cases]
- [x] CHK010 Is a task whose region names no song section kept in the view? [Coverage, Spec §US2 scenario 2]

## Non-Functional, Privacy and Safety

- [x] CHK011 Is replay of stored sessions unchanged and grouping never stored? [Replay, Spec §FR-008]
- [x] CHK012 Are tests limited to fixtures and mocks with no provider call, and are mock labels preserved for unreadable records? [Safety, Spec §FR-009, §Edge Cases]
- [x] CHK013 Is the studio widget work marked as a split for the studio window slot? [Scope, Spec §Notes]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
