# Record Kept Checklist: A self-check with other programs keeps a registered run's self-check record

**Purpose**: Are the requirements for keeping and saving the record complete, clear and measurable?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader. `[x]` means that the requirement is well written, not that the code works.

- [x] CHK001 Is it stated for each kind of record and each kind of check whether the result is saved? [Completeness, data-model]
- [x] CHK002 Is it stated what happens with the second file, the observation? [Completeness, Spec §Clarifications]
- [x] CHK003 Is "says registered" defined so that two readers would sort the same record alike? [Clarity, research R3]
- [x] CHK004 Is it stated that the check still runs, and what stays the same about it? [Clarity, Spec §FR-003]
- [x] CHK005 Does the choice not to refuse agree with MG-5366, which refuses? [Consistency, research R2]
- [x] CHK006 Is the extension from development programs to "without programs" recorded with its reason? [Consistency, Spec §Clarifications]
- [x] CHK007 Are an unreadable record, a missing one and one lost earlier each covered? [Coverage, Spec §Edge Cases]
- [x] CHK008 Is the overwriting that remains (registered programs) named? [Coverage, Spec §Assumptions]
- [x] CHK009 Is every text that a person sees given word for word, and marked as waiting for the owner? [Completeness, contract]
- [x] CHK010 Can each success criterion be read from the test's output? [Measurability, Spec §SC-001 to §SC-003]

## Notes

- Ticked only from a reader's written report, named with its sha256 (TICK-RULE).
- Source of the ticks: closeout/reads-5369.md, sha256 742ba9fa64ed2aa825ebbb31fa45b3199bf9db7d04daac67fcd0bad88b9bec35, read at fa622c7774. The texts changed since
  only where that report asked for it (50ca9c463c).
