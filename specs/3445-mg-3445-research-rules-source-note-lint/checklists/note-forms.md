# Note Form Checklist: MG-3445

**Purpose**: Requirements-quality review of the two note forms and what is left alone
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the requirement-quality criterion is met in spec, plan and contracts; it does not mean the
work is done. Evaluated on 2026-12-12 at the lead's request.

## Requirement quality

- [ ] CHK001 - Is each note form described exactly, with what may stand before it? [Clarity, Spec §FR-003, §FR-004]
- [ ] CHK002 - Is the end of a research id defined? [Clarity, Spec §FR-005, §Clarifications]
- [ ] CHK003 - Is it clear which lines with the word "source" are prose and not a note? [Ambiguity, Spec §FR-003]
- [ ] CHK004 - Is the zero-files case consistent between spec and contract? [Consistency, Spec §Edge Cases, §FR-008]
- [ ] CHK005 - Are placeholders and bad examples in backquotes covered? [Coverage, Spec §FR-006]
- [ ] CHK006 - Does each planted file of ledger criterion AC-2 have a scenario with its reason? [Traceability, Spec §US1]
- [ ] CHK007 - Is the boundary to the engineering-ledger lint and to other id kinds stated? [Scope, Spec §Assumptions]

## Questions added on 2026-12-13

- [ ] CHK008 - Is it clear whether the letter case of `From:` matters, as it is for `source`? [Consistency, Spec §FR-003, §FR-004]
- [ ] CHK009 - Is it said whether text may follow the id in a `source:` line? [Clarity, Spec §FR-003]
- [ ] CHK010 - Is it said when an empty rules folder is a failure now that the files are on main? [Coverage, Amendment 001 §A-001]
- [ ] CHK011 - Is it said how a code block is recognised and that a note is one line long? [Clarity, Spec §FR-006, §Edge Cases]

## Notes

- Fixed while evaluating: a missing folder named by the option contradicted the zero-files rule (spec Edge Cases against
  the contract), and notes of more than one line were not addressed.
- `/speckit-implement` reads checklist state but does not modify markers.
