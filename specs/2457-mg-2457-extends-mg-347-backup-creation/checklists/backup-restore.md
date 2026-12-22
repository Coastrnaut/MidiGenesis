# Backup and Restore Equality Requirements Checklist: MG-2457

**Purpose**: Check that the requirements for restored-song equality, refusals and the no-write rules are complete, clear
and consistent before implementation.
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

A reviewer ticks an item (`[x]`) when they judge that the requirements meet it. A tick does not mean the work is done.
`/speckit-implement` reads these marks but does not change them.

## Requirement Completeness

- [ ] CHK001 - Are all parts of a suggestion's linkage that have to stay equal listed (base version, task, proposal, proposal status, content bytes, content identity)? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are the fields of the track digest listed exactly, including every note field? [Completeness, Spec §FR-005]
- [ ] CHK003 - Is it stated which branches the head, named-version and track-digest comparisons cover? [Completeness, Spec §FR-004, §FR-005]
- [ ] CHK004 - Is the "no backup and no staging folder" outcome of a refused backup stated? [Completeness, Spec §FR-006]
- [ ] CHK005 - Is the requirement that a restore never writes the backup tied to evidence that can be checked? [Gap, Spec §FR-010]

## Requirement Clarity

- [ ] CHK006 - Is "content identity" defined for both versions and suggestions? [Clarity, Spec §Assumptions]
- [ ] CHK007 - Is "acknowledged edit" defined in a way that can be observed (the save returned success)? [Clarity, Spec §US3]
- [ ] CHK008 - Is the typed error expected for each refusal named (busy, hash or integrity, exists)? [Clarity, Spec §FR-006, §FR-008, §FR-009]

## Requirement Consistency

- [ ] CHK009 - Do the clarifications on the planted twins agree with the acceptance scenarios and the contract? [Consistency, Spec §Clarifications, contracts/backup-restore-check.md]
- [ ] CHK010 - Is the AC-3 twin consistent with "versions, heads and counts stay the same", given where a suggestion's content is stored? [Consistency, research.md R1]
- [ ] CHK011 - Does the scope section agree with the ledger acceptance (AC-1, AC-2, AC-6 split, AC-3..AC-5 built)? [Consistency, Spec §Scope]

## Acceptance Criteria Quality

- [ ] CHK012 - Does each success criterion have a count or a ratio that can be checked? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK013 - Does each planted fault have a stated expected outcome (which item is named as different)? [Measurability, Spec §US1.2, §US2.3]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are the exception flows (open edit, damaged file, existing target) each covered by a scenario? [Coverage, Spec §US3]
- [ ] CHK015 - Are empty branches, missing suggestion content and transcripts addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is the limit of the simulated interruption (no power-loss claim) stated? [Assumption, Spec §Edge Cases]

## Non-Functional and Constraints

- [ ] CHK017 - Are offline operation and no provider calls stated? [Non-Functional, Spec §Assumptions]
- [ ] CHK018 - Is byte-identity of goldens, fixtures and the schema required, with a rule for naming any product gap? [Constraint, Spec §FR-011]
- [ ] CHK019 - Is the rule "deleting a backup never removes musical work" given an observable check? [Coverage, Spec §FR-010]

## Notes

- Items are reviewed against spec.md, plan.md, research.md and the contract before `/speckit-analyze`.
