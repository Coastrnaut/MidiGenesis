# Proposal Checklist: MG-3953 proposal by candidate id

**Purpose**: Quality of the requirements for the start revision, refusals, locks and permissions, and unchanged callers
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It does not mean that the work is done.

## Requirement Completeness

- [x] CHK001 Is it said how a session comes to the song of the workspace? [Completeness, Spec §FR-002] - FR-002 and Clarifications 1
- [x] CHK002 Are all inputs that must be refused listed with a code each? [Completeness, Spec §FR-007] - FR-007 names seven; US3 and Edge Cases give the codes
- [x] CHK003 Is it said what is stored after a refusal? [Completeness, Spec §FR-007] - FR-007: nothing

## Requirement Clarity

- [x] CHK004 Is the start revision defined for a candidate made from another candidate? [Clarity, Spec §Edge Cases] - Edge Cases 2: the revision at which the song was opened
- [x] CHK005 Is the condition for a stale proposal decidable? [Clarity, Spec §FR-005] - FR-005: three revisions must be equal
- [x] CHK006 Is the order of the refusals fixed when several apply? [Clarity, Spec §FR-007] - FR-007, last part
- [x] CHK007 Is it said how long a discarded id is known? [Clarity, Spec §FR-007] - FR-007: while the session is open, the last 256

## Requirement Consistency

- [x] CHK008 Do the lock and permission requirements agree with those of a proposal by text? [Consistency, Spec §FR-006] - FR-006: the same steps
- [x] CHK009 Is the kept content the same whichever way it is sent? [Consistency, Spec §FR-004] - FR-004: the same content hash
- [x] CHK010 Do the requirements for the song server and for the roles inside the studio agree? [Consistency, Spec §FR-003, §FR-009] - FR-003 is limited to the song server; FR-009 keeps the roles' entry

## Acceptance Criteria Quality

- [x] CHK011 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-004] - 100%, 10 refusals with 0 versions, unchanged tests, 5 faults
- [x] CHK012 Does each acceptance criterion of the ledger appear in a scenario with its planted fault? [Measurability, Spec §US1 to §US4] - AC-1 US1.2, AC-2 US2.1 and US2.2, AC-3 US3, AC-4 US4.1 and US4.2

## Scenario and Edge Case Coverage

- [x] CHK013 Are requirements defined for a song that moves on while it is open? [Coverage, Spec §Edge Cases] - Edge Cases 3 and US2.1
- [x] CHK014 Are a song without a plan, a closed session and an unchanged candidate covered? [Coverage, Spec §Edge Cases] - Edge Cases 4 to 6
- [x] CHK015 Is the server without leave to propose covered? [Coverage, Spec §US2] - US2.3 and Assumptions 1

## Dependencies and Assumptions

- [x] CHK016 Is it said what happens to a plan that was changed in the session? [Assumption, Spec §Assumptions] - Assumptions 2: only the music is proposed
- [x] CHK017 Is the part of the ledger row that is left out named with its reason? [Assumption, Spec §FR-010] - FR-010 and Assumptions 3: `workspace.revise_song`
