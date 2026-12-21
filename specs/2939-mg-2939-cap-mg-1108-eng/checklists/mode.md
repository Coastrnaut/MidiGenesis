# Mode Realisation Requirements Checklist: Minor mode on unseen minor plans (MG-2939)

**Purpose**: Unit tests for the requirements of the minor-mode check
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are the four plan kinds and the rule of each named? [Completeness, Spec §FR-001, §FR-004]
- [ ] CHK002 - Is the realisation path fixed to the product's A2 path rather than a copy? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are the raised degrees defined as pitch classes relative to the declared tonic? [Completeness, Research R2]
- [ ] CHK004 - Are all four planted runs listed? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 - Is "under a chord that asks for it" defined (chord containing the pitch class at the note onset)? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the share defined (duration-weighted, pitched non-drum notes) with the 1% threshold? [Clarity, Research R2]
- [ ] CHK007 - Is the mode-unknown allowance limited to ambiguous/third_poor with the declared tonic? [Clarity, Spec §US2]
- [ ] CHK008 - Is the pool ranking order, including ties, defined? [Clarity, Spec §Edge Cases, Research R4]

## Consistency

- [ ] CHK009 - Do the rules agree between spec FR-004 and the contract? [Consistency]
- [ ] CHK010 - Is the A1 exclusion consistent across spec and plan? [Consistency, Spec §Clarifications]

## Coverage and Edge Cases

- [ ] CHK011 - Are realisation errors, silent songs and unparsable numerals covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Does the pool requirement include a check that the comparison can see a difference? [Coverage, Spec §US3-AS2]

## Non-Functional and Honesty

- [ ] CHK013 - Are Qt-free, offline, runtime and no-golden-change stated? [Non-Functional, Spec §FR-007, §SC-004]
- [ ] CHK014 - Are the plans required to be original and outside the tuning and holdout sets? [Assumption, Spec §Assumptions]
- [ ] CHK015 - Is the MG-1054 threshold stated as unchanged (no tuning of the rule to pass)? [Honesty, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
