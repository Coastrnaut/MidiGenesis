# Lock and Words Checklist: A locked note stays in its track

**Purpose**: Check the quality of the requirements for moved locked notes and dropped words
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: These items belong to the reviewer. `[x]` means the reviewer found the requirement good enough, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all ways that change a whole song covered by the refusal requirement? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it specified what the refusal has to name? [Completeness, Spec §FR-002]
- [ ] CHK003 Is it specified which words are named, and what still has them? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 Is "its own track" defined for tracks without a number and for tracks of one name? [Clarity, Spec §Clarifications]
- [ ] CHK005 Is it clear that words are named and not kept? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK006 Does the refusal agree with ruling 296 and with the other lock violations? [Consistency, Spec §FR-001]
- [ ] CHK007 Does the wording for words agree with MG-4123? [Consistency, Contract]

## Scenario and Edge Case Coverage

- [ ] CHK008 Is the merge of a draft in which the note moved earlier covered? [Coverage, Spec §US1]
- [ ] CHK009 Is a track that is gone covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 Is an output that replaces the base covered? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK011 Can SC-001 to SC-003 be counted without knowing the code? [Measurability, Spec §SC-001]
- [ ] CHK012 Do the planted faults cover both stories? [Measurability, Spec §FR-006]

## Notes

- `/speckit-implement` reads these boxes and does not change them.
