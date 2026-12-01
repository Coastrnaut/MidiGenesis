# Pause, Resume and Recovery Checklist: MG-370 Pause and resume

**Purpose**: Unit tests for the requirements of pausing after the current atomic task, cancelling pending jobs and resuming from durable state.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Is the "atomic task" boundary a pause waits for defined? [Completeness, Clarifications]
- [x] CHK002 - Are all "pending jobs" enumerated (ready tasks, never-sent requests)? [Completeness, Spec §FR-003]
- [x] CHK003 - Are all contents of the resume plan listed? [Completeness, Spec §FR-005]
- [x] CHK004 - Are the durable records of pause, settle and resume specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "last durable checkpoint" defined (which branch, which record)? [Clarity, Spec Assumptions, Clarifications]
- [x] CHK006 - Is it unambiguous that resume never sends unknown or incomplete requests? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK007 - Is pausing consistent with the MG-359 rule that only the person changes tasks on a paused session? [Consistency, Clarifications]
- [x] CHK008 - Are abandoned never-sent requests consistent with MG-341 choices (send / abandon)? [Consistency, Clarifications]
- [x] CHK009 - Do pause gates combine with the MG-367..MG-369 mode gates without conflict? [Consistency, Spec Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 - Are "no regeneration" and "no resend" measurable as unchanged histories and attempt counts? [Measurability, Spec §SC-002, §SC-003]

## Scenario Coverage

- [x] CHK011 - Is a crash while pausing covered? [Recovery, Spec Edge Cases]
- [x] CHK012 - Is pausing with no running task covered? [Alternate Flow, Spec US1 scenario 3]
- [x] CHK013 - Are tasks waiting approval addressed during pause? [Coverage, Spec Edge Cases]

## Non-Functional Requirements

- [x] CHK014 - Is it required that pause/resume send nothing? [Security, Spec §FR-008]
- [x] CHK015 - Is store parity required? [Durability, Spec §FR-008]

## Dependencies & Assumptions

- [x] CHK016 - Is the dispatcher's responsibility to call admission and settle documented? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; person-only approvals bound to plan digests, protected main, bounded autonomous runs, safe pause and stop_token cancellation cross-checked against tests.
