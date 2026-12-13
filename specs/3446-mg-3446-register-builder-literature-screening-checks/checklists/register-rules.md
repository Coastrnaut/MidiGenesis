# Register Rules Checklist: MG-3446

**Purpose**: Requirements-quality review of the nine rules and of the known old breaks
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the requirement-quality criterion is met in spec, plan and contracts; it does not mean the
work is done. Evaluated on 2026-12-12 at the lead's request.

## Requirement quality

- [x] CHK001 - Does every rule name the files, the fields and the exact allowed values? [Completeness, Spec §FR-002 to §FR-010]
- [x] CHK002 - Is the unit that is counted clear for each rule, so that two people get the same number? [Measurability, Spec §FR-008, §FR-013]
- [x] CHK003 - Is each of RP-388 sections 1 to 7 covered by a rule, and each left-out item of section 8 named with a reason? [Coverage, Spec §Assumptions]
- [x] CHK004 - Is it clear what happens with new, known and repaired breaks? [Completeness, Spec §FR-011, §US2]
- [x] CHK005 - Is it consistent that missing fields can never be recorded as known? [Consistency, Spec §FR-012]
- [x] CHK006 - Is the RP-385 case (own experiment entered as literature) covered? [Traceability, Spec §FR-010]
- [x] CHK007 - Is it stated that no research file and no research script is changed? [Constraint, Spec §FR-001, §Clarifications]
- [x] CHK008 - Are missing files, letter case and empty parts of a record addressed? [Coverage, Spec §Edge Cases]

## Questions added on 2026-12-13

- [x] CHK009 - Is it said on which branch the real records lie and who runs the check there? [Dependency, Spec §SC-001, Amendment 001]
- [x] CHK010 - Is the state of the records that the table describes named, so that another person can write the same table? [Measurability, Amendment 001 §A-001]
- [x] CHK011 - Is it said what happens when a break is found that is neither old nor repaired? [Coverage, Amendment 001]
- [x] CHK012 - Is the order of the table's lines defined? [Clarity, Spec §FR-011]

## Notes

- Fixed while evaluating: what counts as one screening reversal was open (FR-008), and a link that is missing in the matrix
  was not addressed (FR-009).
- Evaluated again after the second reading: CHK003 did not hold, because only the key of a superseded row was asked for
  and not whether that row exists (RP-388 section 5 and section 8 item 4); FR-008 now asks for it. CHK002 and CHK004 were
  checked against the new FR-011 and FR-013.
- `/speckit-implement` reads checklist state but does not modify markers.
- Checked again on 2026-12-13, after the code was written, every item from the start. CHK009 to CHK011 were open and are answered by amendment
  001. CHK012 was open too: the amendment now names the order. SC-001 is read as amendment 001 says (the records are on `research/paper`).
