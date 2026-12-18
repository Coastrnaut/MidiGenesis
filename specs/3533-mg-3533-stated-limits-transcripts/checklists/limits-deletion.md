# Requirements Checklist: Product limits are stated, and deleted transcripts are gone (MG-3533)

**Purpose**: Unit tests for the requirements of the stated limits and the deletion proof
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate, not that the work is done. Reviewed by the
feature agent on 2026-12-18 under the lead's standing rule (checklists reviewed before analyze).

## Requirement Completeness

- [x] CHK001 Does each of rows E2, E3, E4, E5 have its own requirement naming the target guide? [Completeness, Spec §FR-001..FR-004]
- [x] CHK002 Is row E7 given a requirement for a recorded reason? [Completeness, Spec §FR-005, Research §Row dispositions]
- [x] CHK003 Are all file kinds named in AC-2 (database, log, temporary files) covered by the search requirement? [Completeness, Spec §Edge Cases, Assumptions]
- [x] CHK004 Is "the song is unchanged" defined by observable facts (version, history length, stored music)? [Clarity, Spec §SC-003]

## Requirement Clarity

- [x] CHK005 Is the sampling period in E2 tied to the code value rather than free text? [Clarity, Spec §FR-001]
- [x] CHK006 Is E5's wording reconciled with what the recovery tests actually do? [Clarity, Spec §Clarifications Q1]
- [x] CHK007 Is E4's "still open" reconciled with MG-540's recorded state? [Consistency, Spec §Clarifications Q2]

## Acceptance Criteria Quality

- [x] CHK008 Is a positive control (a hit before deletion) required so that 0 hits after deletion is meaningful? [Measurability, Spec §US2 scenario 1, §SC-002]
- [x] CHK009 Are the success counts explicit (4 of 4 rows, 1 reason, 0 files)? [Measurability, Spec §SC-001, §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK010 Is the exception path (a hit after deletion) defined, including who is told and that it is not fixed here? [Exception Flow, Spec §Edge Cases, §FR-007]
- [x] CHK011 Are copies outside the workspace folder (backups, exports) explicitly out of scope? [Scope, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK012 Is the reason for a test cipher (real cipher output cannot be planted) documented? [Assumption, Spec §Assumptions]
- [x] CHK013 Is the lead's approval of the test-only change recorded? [Dependency, Spec §Assumptions]
- [x] CHK014 Is the separation from MG-2537 (the warning before a delete) stated? [Scope, Spec §Input]

## Notes

- 14/14 items reviewed and met; no spec change needed.
