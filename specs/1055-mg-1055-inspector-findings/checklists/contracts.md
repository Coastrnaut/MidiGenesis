# Contract Quality Checklist: Inspector findings and opt-in findings JSON

**Purpose**: Unit tests for the MG-1055 requirements (hanging note, explicit section emptiness, register clash measure,
selection filter, opt-in flag parity)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist is a reviewer-owned requirements-quality review artifact. Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.
**Marker Semantics**: `[x]` means the criterion has been reviewed and satisfied for requirements quality. It does not mean implementation work is complete.

Depth: standard. Audience: reviewer before implement.

## Requirement Completeness

- [ ] CHK001 Is the matching rule from an import warning to a closed note fully specified, including the no-match and many-match cases? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the no-import-report behaviour stated in the functional requirements, not only in edge cases? [Completeness, Spec §FR-001, §Edge Cases]
- [ ] CHK003 Is the repair preview's content (proposed end and its rule) specified? [Completeness, Spec §FR-002]
- [ ] CHK004 Is what `studio adherence --findings` computes specified when no brief is given? [Completeness, Gap]
- [ ] CHK005 Is the studio catalogue change (parameter and optional output member) required? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 Are the register clash thresholds and the overlap formula stated as numbers and a formula? [Clarity, Spec §FR-004, §Clarifications]
- [ ] CHK007 Is "overlaps the selection" defined for notes, track and range selections? [Clarity, Spec §FR-005]
- [ ] CHK008 Is the whole-song fallback for songs without sections stated for the clash check? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK009 Is the section-emptiness rule consistent with MG-1054's `silent` and excluded-role rules? [Consistency, Spec §FR-003]
- [ ] CHK010 Do exit-code statements for `--findings` agree with the existing exit-code table? [Consistency, Spec §US4]

## Acceptance Criteria Quality

- [ ] CHK011 Do R8F21-AC01, AC02 and AC03 each map to a scenario and a success criterion? [Traceability, Spec §SC-001..SC-003]
- [ ] CHK012 Is the golden file and the test that compares it named? [Measurability, Gap]
- [ ] CHK013 Is the byte-identity guarantee without the flag measurable on named tests? [Measurability, Spec §SC-004]

## Scenario and Edge Coverage

- [ ] CHK014 Are negative cases (repair not saved, real missing role caught, separated registers, drums excluded) specified? [Coverage, Spec §US1-US3]
- [ ] CHK015 Are repeated-flag and single-track cases specified? [Coverage, Spec §Edge Cases]

## Non-Functional and Dependencies

- [ ] CHK016 Are read-only, offline and deterministic constraints stated? [Non-Functional, Spec §FR-008]
- [ ] CHK017 Is the decision not to edit the SMF reader (MG-1038's file) recorded as an assumption? [Dependency, Spec §Assumptions]
- [ ] CHK018 Is the advisory register clash free of quality or dissonance claims in its required wording? [Non-Functional, Spec §US3]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
