# Obligations Checklist: System requirements (new requirements, level 2)

**Purpose**: Unit tests for the requirements of the system requirement layer and the legacy obligation dispositions
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Is the set of obligations to list defined (which lines, which files, amendments included)? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are all disposition words and the target each needs listed? [Completeness, Spec §FR-004]
- [ ] CHK003 - Are all failure cases of the disposition check listed? [Completeness, Spec §FR-005]
- [ ] CHK004 - Are the mandatory fields of a system `req` stated, including acceptance and verification category? [Completeness, Spec §FR-001]
- [ ] CHK005 - Are the metamodel version 3 changes listed in one requirement? [Completeness, Spec §FR-012]

## Requirement Clarity

- [ ] CHK006 - Is "pinned commit" defined (where it is written and how a mismatch is treated)? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "same text" for copied acceptance defined so two reviewers reach the same answer? [Clarity, Spec §FR-007]
- [ ] CHK008 - Are the allowed signers and the protected-row rule stated? [Clarity, Spec §FR-004]
- [ ] CHK009 - Is "orphan" defined for both `req` and `need` records? [Clarity, Spec §FR-006]
- [ ] CHK010 - Is the amendment item id form stated so it does not collide with the spec's own FR ids? [Clarity, Gap]

## Requirement Consistency

- [ ] CHK011 - Is the alias form consistent with MG-1171 FR-007 and with amendment items? [Consistency, Spec §FR-008]
- [ ] CHK012 - Are the edge cases (split obligation, duplicate obligations, business-outcome SC) consistent with the disposition target rules? [Consistency, Spec §Edge Cases]
- [ ] CHK013 - Is the treatment of recovered behaviour (only `proposed`, reviewed) consistent with MG-1176? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK014 - Are SC-001 and SC-002 measurable from the count line alone? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK015 - Is each planted fixture tied to the finding it must produce? [Measurability, Spec §FR-011]

## Non-Functional and Independence

- [ ] CHK016 - Is it stated that `specs/` is read only through git and never changed, and that holdout paths are refused? [Coverage, Spec §FR-010]
- [ ] CHK017 - Is a time bound given for the obligations step and rule check? [Gap]

## Dependencies and Assumptions

- [ ] CHK018 - Are the dependencies on MG-1176, RP-230 and the docs command's new step stated? [Dependency, Spec §Assumptions]
- [ ] CHK019 - Is the boundary with later folder retirement (MG-1180, MG-1181) stated? [Dependency, Spec §Assumptions]
