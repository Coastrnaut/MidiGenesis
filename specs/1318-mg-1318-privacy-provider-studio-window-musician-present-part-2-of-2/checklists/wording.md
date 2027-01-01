# Wording Checklist: The Compose box names the AI that is asked

**Purpose**: Requirements quality of the box's name in every provider state
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the build.

## Completeness

- [ ] CHK001 Is the exact text of the box given for every provider state? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Is the state "chosen but not usable" given its own rule? [Completeness, Spec §FR-001, US1 scenario 3]
- [ ] CHK003 Is the spoken name specified as well as the shown text? [Completeness, Spec §FR-003]

## Clarity

- [ ] CHK004 Is it clear what decides the name: the choice of the provider, not its readiness? [Clarity, Spec §Clarifications]
- [ ] CHK005 Is "no new promise" turned into a rule that can be checked? [Clarity, Spec §FR-005]

## Consistency

- [ ] CHK006 Do the box, the consent question and the receiver of the request have one rule for the provider's name? [Consistency, Spec §FR-004]
- [ ] CHK007 Do the edge cases agree with "Not in this feature" about a change while the window is open? [Consistency, Spec §Edge Cases]

## Measurability and coverage

- [ ] CHK008 Can SC-001 to SC-003 be checked with the states that are listed? [Measurability, Spec §SC-001]
- [ ] CHK009 Is every point of the ledger entry either required here or named with the id that has it? [Coverage, Spec §Not in this feature]
- [ ] CHK010 Is the new wording marked as reversible and for the owner? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them. An outside judge ticks them.
