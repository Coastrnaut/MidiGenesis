# Second Writers Checklist: Shared run files keep every line when two programs write

**Purpose**: Check that the requirements for the event log, the progress list, the selection and the key file are complete and clear
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: Reviewer-owned. `[x]` means that the reviewer found the requirement's quality sufficient, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all four files with a second writer named, and is it stated for each what a held file leads to? [Completeness, Spec §FR-006, §FR-009, §FR-011]
- [ ] CHK002 Is it stated what happens to text that was cut off before this feature? [Completeness, Spec §FR-003, §FR-013]
- [ ] CHK003 Is it stated what the person learns when an entry can't be written at all, for both lists? [Completeness, Spec §FR-014, §Edge Cases]
- [ ] CHK004 Are both kinds of result folder covered for going back? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK005 Is "held too long" given in seconds for every file? [Clarity, Spec §FR-005, §FR-006, §FR-009, §FR-011]
- [ ] CHK006 Is "one stall" defined so that two programs can agree on it? [Clarity, Spec §FR-005, data-model]
- [ ] CHK007 Is it clear which steps of going back belong to one turn? [Clarity, Spec §FR-007]
- [ ] CHK008 Is every new sentence that a person can read given word for word, and does it say that nothing changed where that is so? [Clarity, contracts/shared-files.md]

## Requirement Consistency

- [ ] CHK009 Is the exception for a stall entry consistent with "every entry is in the log"? [Consistency, Spec §FR-001, §FR-005, §FR-006]
- [ ] CHK010 Do the waits in the requirements fit the times in the success criteria? [Consistency, Spec §FR-006, §FR-009, §SC-005]
- [ ] CHK011 Is it justified that a log entry is added without a turn, while a selection and an account are not? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK012 Are the numbers of programs, entries and races given for each story? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK013 Does each requirement have a test or a plant that would show today's fault? [Traceability, plan §Plants]

## Edge Case Coverage

- [ ] CHK014 Are a missing file, a last line without its line end, and a program that ends during its turn covered? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Is the case of an older program that takes no turn addressed? [Coverage, Spec §Assumptions]

## Non-Functional Requirements

- [ ] CHK016 Is it stated that key text never appears in a message, a log or test output? [Security, Spec §FR-012]

## Dependencies & Assumptions

- [ ] CHK017 Is it stated which entry of the two lists a paid request depends on, and what happens when that entry can't be written? [Assumption, Spec §Assumptions]
- [ ] CHK018 Are the waits of the usage state file and the settling of a damaged line named as other features? [Scope, Spec §Out of Scope]

## Notes

- Items stay open for the outside judge. `/speckit-implement` reads this state and doesn't change it.
