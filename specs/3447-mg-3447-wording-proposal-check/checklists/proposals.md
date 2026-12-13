# Proposal Rules Checklist: Check of research wording proposals

**Purpose**: Are the proposal rules complete, clear and testable?
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the requirement-quality criterion is met in spec, plan and contracts; it does not mean the
work is done. Evaluated on 2026-12-12 at the lead's request.

## Requirement quality

- [ ] CHK001 - Is it defined which entries of a review file count as proposals? [Clarity, Spec FR-001]
- [ ] CHK002 - Are the rules for choosing the target file given in order, with the result when none fits? [Completeness, Spec FR-003]
- [ ] CHK003 - Is "word for word" defined for both kinds of target file? [Clarity, Spec FR-005]
- [ ] CHK004 - Is it stated why the gate check does not look for old texts, and does this agree with FR-004 and FR-005? [Consistency, Spec Edge Cases]
- [ ] CHK005 - Are missing, unreadable and proposal-free review files covered? [Coverage, Spec Edge Cases, contract]
- [ ] CHK006 - Does each failure have its own reason that a planted case can compare? [Measurability, Spec SC-002, contract]
- [ ] CHK007 - Are the parts left to people (recounting numbers, applying, free-text proposals) named? [Scope, Spec Assumptions]

## Questions added on 2026-12-13

- [ ] CHK008 - Is it said on which branch the review files lie and who runs the check there? [Dependency, Spec §FR-004, Amendment 001]
- [ ] CHK009 - Is it clear whether the old text must stand in the named place or anywhere in the target file? [Ambiguity, Spec §FR-005]
- [ ] CHK010 - Is it said how differences in line ends are treated? [Clarity, Spec §FR-005]

## Notes

- Evaluated on 2026-12-12 against spec.md and plan.md.
- CHK005 failed at first: the spec did not say what a named file without proposals means. Added to Edge Cases.
- `/speckit-implement` reads checklist state but does not modify markers.
