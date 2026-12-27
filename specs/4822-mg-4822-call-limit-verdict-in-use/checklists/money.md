# Money Checklist: The call-limit check and the rate-limit wait are used by the product (MG-4822)

**Purpose**: Judge whether the requirements about counted, held and refused requests are complete, unambiguous and testable
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to the reviewer. `[x]` means that the requirement's wording is good enough; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is it specified where the independent count is taken, with and without a budget session? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all shown numbers named, and what each is compared with? [Completeness, Spec §FR-002]
- [ ] CHK003 Is it stated that a failed check sends, resends and changes nothing? [Completeness, Spec §FR-003]
- [ ] CHK004 Are the routes named to which the wait applies, and those that stay as they are? [Completeness, Spec §FR-005, §FR-009]

## Requirement Clarity

- [ ] CHK005 Is "refused before it left" distinguishable from a lost request in the counts? [Clarity, Spec §FR-004]
- [ ] CHK006 Is "longest retry wait" given as a value and a setting? [Clarity, Spec §Assumptions]
- [ ] CHK007 Is it clear from when to when the wait runs, and what ends or forgets it? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK008 Do the wait and "nothing is sent by itself" fit together: is each request still the person's own act? [Consistency, Spec §FR-006]
- [ ] CHK009 Do the requirements exclude that the wait replaces a consent, an approval or a limit? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK010 Can "not before the wait has passed" be measured independently of the program? [Measurability, Spec §SC-003]
- [ ] CHK011 Is a secret repeat part of the acceptance, with the expected report? [Acceptance Criteria, Spec §SC-002]

## Edge Cases and Non-Functional

- [ ] CHK012 Is it defined what the person sees and can do after a refusal for a long wait? [Coverage, Spec §FR-008]
- [ ] CHK013 Are a spend refusal and a rate limit without a named wait distinguished? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is the end of the program during a wait covered? [Edge Case, Spec §User path]
