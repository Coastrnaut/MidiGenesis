# Refusal Requirements Quality Checklist: unmeasured v4 gates refuse

**Purpose**: Unit tests for the requirements of the not-measured refusal
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the item satisfied (reviewed in the autonomous run at the lead's request;
fixed: FR numbering order).

## Requirement Completeness

- [x] CHK001 - Is the unmeasured condition defined for every gate that can be unmeasured today (hook, range, parse, gate_term, fault_rise)? [Completeness, Spec §User Story 2]
- [x] CHK002 - Is the behaviour for a gate with no row at all specified? [Completeness, Spec §FR-001, §Assumptions]
- [x] CHK003 - Are the readers that must stay unchanged (score, v1 side, editGates) named? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the exit code of a refused check specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is the exact refusal text (`<gate>_not_measured`) and where it appears (status, detail, reasons) specified? [Clarity, Spec §FR-001]
- [x] CHK006 - Is "cannot measure" for gate_term defined, including values unknown in both songs? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Is FR-002 consistent with MG-3718's earlier hook text (replaced, not duplicated)? [Consistency, Spec §FR-002]
- [x] CHK008 - Do codes and schema ids stay consistent with the existing contracts? [Consistency, Spec §FR-004]
- [x] CHK009 - Is the edge case "moved term wins" consistent with FR-001? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 - Do AC-1..AC-3 each map to a measurable outcome (SC-001, SC-002)? [Measurability, Spec §SC]
- [x] CHK011 - Is the corpus impact (rows refused per reason) required to be reported? [Measurability, Spec §SC-003]

- [x] CHK013 - Is the line between an unconfigured gate and an unmeasured one defined, with the status for each? [Clarity, Spec §FR-001, §User Story 2]

## Dependencies and Assumptions

- [x] CHK012 - Is the §9 corpus's missing hook trace stated with how the harness treats it? [Assumption, Spec §Assumptions]

## Research §25 update (2026-12-19)

- [x] CHK014 - Are all four parent/edit measurability combinations of a gate term given one defined outcome? [Completeness, Spec §FR-007]
- [x] CHK015 - Is the place an unknown term is named (key, fields, when present) specified for both sides of a check? [Clarity, Spec §Clarifications b, Contract]
- [x] CHK016 - Is "the same status on both sides" defined for a v1 row that is reported for other terms (title 114)? [Ambiguity, Spec §Clarifications b]
- [x] CHK017 - Is the outcome stated when every gate term is unknown in the parent and the edit? [Edge Case, Spec §Clarifications b]
- [x] CHK018 - Do FR-001 and User Story 2 no longer require a refusal for a term unknown in both songs? [Consistency, Spec §FR-001, §FR-007]
- [x] CHK019 - Is target score byte identity stated together with the new naming key, so the two do not conflict? [Consistency, Spec §FR-003, §Clarifications b]
- [x] CHK020 - Is editGates' behaviour for cases a, b and c stated, and is it consistent with FR-003 and User Story 3? [Consistency, Spec §Edge Cases, §FR-003]
- [x] CHK021 - Is no-op bit identity defined by a checkable condition (every credited family value equal to the parent's) rather than by "byte-identical files"? [Measurability, Spec §FR-008]
- [x] CHK022 - Does SC-001a name the planted test and each of cases a, b and c with its expected result? [Measurability, Spec §SC-001a]
- [x] CHK023 - Is the observed bug (114/139, development.transformation_diversity, empty detail) recorded as the motivating evidence with its source? [Traceability, Spec §Clarifications b]
- [x] CHK024 - Is the superseded strict clarification marked as superseded rather than left contradicting FR-007? [Conflict, Spec §Clarifications]

## Research ruling on 9b87a68b48 (2026-12-20)

- [x] CHK025 - Does FR-003 state one case-b behaviour, with the edit-gate function failing the row and never reporting it as pass? [Consistency, Spec §FR-003]
- [x] CHK026 - Do User Story 3 scenario 3, the Edge Cases and the superseded editGates clarification agree with the amended FR-003? [Conflict, Spec §User Story 3, §Edge Cases, §Clarifications]
- [x] CHK027 - Is the text line for unmeasured gate terms specified (side, code, metric, parent measured or not)? [Clarity, Spec §FR-009]
- [x] CHK028 - Is the gate_terms_all_unmeasured flag defined for each side, with when it is written and that it does not refuse? [Completeness, Spec §FR-010]
- [x] CHK029 - Does SC-001b name the CLI test, the parent/edit pair and the expected exit code and reason for case b? [Measurability, Spec §SC-001b]
- [x] CHK030 - Is SC-003's source (research's next §9 rerun) stated, so it is not expected from this branch? [Traceability, Spec §SC-003]
