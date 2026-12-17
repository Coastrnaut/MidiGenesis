# Safety and Failure-Handling Requirements Checklist: MG-3662

**Purpose**: Unit tests for the reader's safety, failure and record requirements
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is every failure cause listed with its code? [Completeness, Spec §FR-004, Contract]
- [x] CHK002 Is the source of the figures limited to Claude Code's own report, excluding credentials and private files? [Completeness, Spec §FR-001]
- [x] CHK003 Is the API-key refusal defined, including that only variable names are recorded? [Completeness, Spec §FR-002]
- [x] CHK004 Is the content of each log line defined? [Completeness, Spec §FR-006, Data model]

## Requirement Clarity

- [x] CHK005 Is the time limit quantified? [Clarity, Spec §FR-004]
- [x] CHK006 Are the exact report lines and the accepted value range stated? [Clarity, Spec §FR-003]
- [x] CHK007 Is "fresh" defined with a number of seconds? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK008 Are the pause and stop thresholds the guard's own, not redefined here? [Consistency, Spec §FR-005]
- [x] CHK009 Are hand readings and automatic readings consistent about which one the guard uses? [Consistency, Spec §FR-010]

## Scenario Coverage

- [x] CHK010 Is recovery after a failure (a later valid reading) defined? [Recovery, Spec §FR-004]
- [x] CHK011 Is the behaviour when the log cannot be written defined? [Exception, Edge Cases]
- [x] CHK012 Is the reopen/start-up case excluded from reading? [Coverage, Spec §FR-007]

## Non-Functional

- [x] CHK013 Is the report text excluded from storage and logs? [Privacy, Spec §FR-009]
- [x] CHK014 Is the bare mode excluded? [Security, Spec §FR-001]
- [x] CHK015 Is a cancel/stop of a reading in progress addressed? [Gap]

## Notes

- Review 2026-12-17 (autonomous): CHK015 was a gap; FR-011 and an edge case were added (a reading ends within its limit
  and is never left running). All 15 items met.
