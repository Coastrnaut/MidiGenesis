# Metamorphic Testing Requirements Checklist: Engine, analyzer and export metamorphic suite

**Purpose**: Unit tests for the requirements of MG-715 (relations, expectations, verdicts, records)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is every component class named in the scope (engines, analyzers, SMF export/import, MGL compile) given at least one relation with a stated expectation? [Completeness, Spec §FR-001..003]
- [x] CHK002 Is "the catalog" of engines defined precisely enough to count it (which registry, enabled only, which input and seed)? [Completeness, Spec §Clarifications]
- [x] CHK003 Are the four verdict values and the rule choosing among them defined? [Completeness, Spec §FR-001, data-model]
- [x] CHK004 Are the recorded file locations and their schema named? [Completeness, Spec §FR-004, contracts]
- [x] CHK005 Is the motif used by the motif finder defined (source track, number of notes, how it follows the transform)? [Completeness, Spec §US2-AS4]

## Requirement Clarity

- [x] CHK006 Is the engine equivariance comparison specified field by field (which note fields, order, pitch map)? [Clarity, Spec §US1-AS1, Clarifications]
- [x] CHK007 Are the transposition, shift and permutation parameter values fixed for every suite? [Clarity, Spec §Clarifications, contracts]
- [x] CHK008 Is the bar range labelled by the chord labeller stated? [Clarity, Spec §US2-AS2]
- [x] CHK009 Is "not declared" distinguished from "not checkable" and from an inapplicable case? [Clarity, Spec §Clarifications, Edge Cases]
- [x] CHK010 Is the counterexample content specified (case, expected, actual)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK011 Do the relation names in the spec, the contract and the data model agree? [Consistency, contracts/verdicts.md]
- [x] CHK012 Are the analyzer expectations consistent with the R6-136 component-class expectations (key and pitch "+k", onsets shifted)? [Consistency, research Decision 3]
- [x] CHK013 Is the treatment of engine songs under respelling consistent between the acceptance scenario and the verdict rule? [Consistency, Spec §US3-AS3]

## Acceptance Criteria Quality

- [x] CHK014 Can "no verdict is missing" be measured (a count against the catalog and analyzer list)? [Measurability, Spec §SC-001]
- [x] CHK015 Is the comparison with the record itself testable (a planted altered verdict must be refused)? [Measurability, Spec §SC-003]
- [x] CHK016 Is determinism stated as a measurable outcome (byte-identical tables)? [Measurability, Spec §SC-004, FR-006]

## Scenario and Edge Case Coverage

- [x] CHK017 Are inapplicable transforms (out of MIDI range, before the start) covered so they never count as pass or fail? [Coverage, Spec §US2-AS5, Edge Cases]
- [x] CHK018 Are engine errors and empty outputs covered? [Edge Case, Spec §Edge Cases]
- [x] CHK019 Are songs lacking sections, chords or a top voice covered? [Edge Case, Spec §Edge Cases]
- [x] CHK020 Is the update path for a changed verdict (explicit write, reviewed diff) specified, so failures are recorded rather than hidden? [Coverage, Spec §Clarifications, Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK021 Are offline operation, inputs read and the Qt-free core stated? [Non-functional, Spec §FR-007, plan Constitution Check]
- [x] CHK022 Is a runtime bound stated for each suite? [Non-functional, plan Technical Context]
- [x] CHK023 Are the components this feature depends on named and stated unchanged (MG-707, MG-736, MG-753, MG-623, MG-680)? [Assumption, Spec §Assumptions]

## Notes

- Evaluated 2026-12-06 against spec, plan, research, data model and contract; fixes made in this step: motif definition
  (CHK005), labelled bar range (CHK008), engine songs under respelling (CHK013), MG-680 named as the motif finder's
  source (CHK023).
