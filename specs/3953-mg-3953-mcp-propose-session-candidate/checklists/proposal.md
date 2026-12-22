# Proposal Checklist: MG-3953 proposal by candidate id

**Purpose**: Quality of the requirements for the start revision, refusals, locks and permissions, and unchanged callers
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It does not mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Is it said how a session comes to the song of the workspace? [Completeness, Spec §FR-002]
- [ ] CHK002 Are all inputs that must be refused listed with a code each? [Completeness, Spec §FR-007]
- [ ] CHK003 Is it said what is stored after a refusal? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK004 Is the start revision defined for a candidate made from another candidate? [Clarity, Spec §Edge Cases]
- [ ] CHK005 Is the condition for a stale proposal decidable? [Clarity, Spec §FR-005]
- [ ] CHK006 Is the order of the refusals fixed when several apply? [Clarity, Spec §FR-007]
- [ ] CHK007 Is it said how long a discarded id is known? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK008 Do the lock and permission requirements agree with those of a proposal by text? [Consistency, Spec §FR-006]
- [ ] CHK009 Is the kept content the same whichever way it is sent? [Consistency, Spec §FR-004]
- [ ] CHK010 Do the requirements for the song server and for the roles inside the studio agree? [Consistency, Spec §FR-003, §FR-009]

## Acceptance Criteria Quality

- [ ] CHK011 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK012 Does each acceptance criterion of the ledger appear in a scenario with its planted fault? [Measurability, Spec §US1 to §US4]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are requirements defined for a song that moves on while it is open? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Are a song without a plan, a closed session and an unchanged candidate covered? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Is the server without leave to propose covered? [Coverage, Spec §US2]

## Dependencies and Assumptions

- [ ] CHK016 Is it said what happens to a plan that was changed in the session? [Assumption, Spec §Assumptions]
- [ ] CHK017 Is the part of the ledger row that is left out named with its reason? [Assumption, Spec §FR-010]
