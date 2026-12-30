# Record Kept Checklist: A self-check with other programs keeps a registered run's self-check record

**Purpose**: Are the requirements for keeping and saving the record complete, clear and measurable?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader. `[x]` means that the requirement is well written, not that the code works.

- [ ] CHK001 Is it stated for each kind of record and each kind of check whether the result is saved? [Completeness, data-model]
- [ ] CHK002 Is it stated what happens with the second file, the observation? [Completeness, Spec §Clarifications]
- [ ] CHK003 Is "says registered" defined so that two readers would sort the same record alike? [Clarity, research R3]
- [ ] CHK004 Is it stated that the check still runs, and what stays the same about it? [Clarity, Spec §FR-003]
- [ ] CHK005 Does the choice not to refuse agree with MG-5366, which refuses? [Consistency, research R2]
- [ ] CHK006 Is the extension from development programs to "without programs" recorded with its reason? [Consistency, Spec §Clarifications]
- [ ] CHK007 Are an unreadable record, a missing one and one lost earlier each covered? [Coverage, Spec §Edge Cases]
- [ ] CHK008 Is the overwriting that remains (registered programs) named? [Coverage, Spec §Assumptions]
- [ ] CHK009 Is every text that a person sees given word for word, and marked as waiting for the owner? [Completeness, contract]
- [ ] CHK010 Can each success criterion be read from the test's output? [Measurability, Spec §SC-001 to §SC-003]

## Notes

- Ticked only from a reader's written report, named with its sha256 (TICK-RULE).
