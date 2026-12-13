# Register Rules Checklist: MG-3446

**Purpose**: Requirements-quality review of the nine rules and of the known old breaks
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the requirement-quality criterion is met in spec, plan and contracts; it does not mean the
work is done. Evaluated on 2026-12-12 at the lead's request.

## Requirement quality

- [ ] CHK001 - Does every rule name the files, the fields and the exact allowed values? [Completeness, Spec §FR-002 to §FR-010]
- [ ] CHK002 - Is the unit that is counted clear for each rule, so that two people get the same number? [Measurability, Spec §FR-008, §FR-013]
- [ ] CHK003 - Is each of RP-388 sections 1 to 7 covered by a rule, and each left-out item of section 8 named with a reason? [Coverage, Spec §Assumptions]
- [ ] CHK004 - Is it clear what happens with new, known and repaired breaks? [Completeness, Spec §FR-011, §US2]
- [ ] CHK005 - Is it consistent that missing fields can never be recorded as known? [Consistency, Spec §FR-012]
- [ ] CHK006 - Is the RP-385 case (own experiment entered as literature) covered? [Traceability, Spec §FR-010]
- [ ] CHK007 - Is it stated that no research file and no research script is changed? [Constraint, Spec §FR-001, §Clarifications]
- [ ] CHK008 - Are missing files, letter case and empty parts of a record addressed? [Coverage, Spec §Edge Cases]

## Questions added on 2026-12-13

- [ ] CHK009 - Is it said on which branch the real records lie and who runs the check there? [Dependency, Spec §SC-001, Amendment 001]
- [ ] CHK010 - Is the state of the records that the table describes named, so that another person can write the same table? [Measurability, Amendment 001 §A-001]
- [ ] CHK011 - Is it said what happens when a break is found that is neither old nor repaired? [Coverage, Amendment 001]
- [ ] CHK012 - Is the order of the table's lines defined? [Clarity, Spec §FR-011]

## Notes

- Fixed while evaluating: what counts as one screening reversal was open (FR-008), and a link that is missing in the matrix
  was not addressed (FR-009).
- Evaluated again after the second reading: CHK003 did not hold, because only the key of a superseded row was asked for
  and not whether that row exists (RP-388 section 5 and section 8 item 4); FR-008 now asks for it. CHK002 and CHK004 were
  checked against the new FR-011 and FR-013.
- `/speckit-implement` reads checklist state but does not modify markers.
