# Rules Checklist: MG-3444

**Purpose**: Requirements-quality review of the ledger rules, their reasons and the limits of the check
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the requirement-quality criterion is met in spec, plan and contracts; it does not mean the
work is done. Evaluated on 2026-12-12 at the lead's request.

## Requirement quality

- [x] CHK001 - Are all required fields named, with their type and whether they may be empty? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK002 - Is the form of an id exact enough that two readers would judge the same text alike? [Clarity, Spec §FR-005]
- [x] CHK003 - Is the list of status words closed? [Completeness, Spec §FR-006]
- [x] CHK004 - Does each planted copy of ledger criterion AC-2 have a scenario with its own reason text? [Traceability, Spec §US1]
- [x] CHK005 - Are parent fields with several ids and circular parents covered? [Coverage, Spec §FR-007, §Edge Cases]
- [x] CHK006 - Is it consistent across spec and contract that an unknown field is a note and not a failure? [Consistency, Spec §FR-010]
- [x] CHK007 - Is the planned move of the file covered without a second place to edit? [Coverage, Spec §FR-002, §US1 scenario 6]
- [x] CHK008 - Are the research checks that are left out listed with the reason? [Scope, Spec §Assumptions]

## Questions added on 2026-12-13

- [x] CHK009 - Is it said which type each top-level field must have and whether it may be empty? [Completeness, Amendment 001 §A-001]
- [x] CHK010 - Is it said that the text of `superseded_by` is not looked up? [Clarity, Amendment 001]
- [x] CHK011 - Does every reason text of the contract belong to a requirement, and every failing requirement to a reason text? [Traceability]
- [x] CHK012 - Is it said that the counts in the documents are examples, so that a grown ledger doesn't break them? [Consistency, Amendment 001]

## Notes

- Fixed while evaluating: whether `current` may be null and what an empty item list means were not said (FR-003, contract).
- `/speckit-implement` reads checklist state but does not modify markers.
- Checked again on 2026-12-13, after the code was written, every item from the start against spec, contract and amendment 001. CHK009 was the
  one gap: the spec asked only whether a top-level field is there. Amendment 001 (A-001) names the types and the reason text.
