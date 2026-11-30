# Localization Quality Checklist: MG-272 Metric localization

**Purpose**: Unit tests for the requirements text of metric localization.
**Created**: 2026-11-30
**Defaults (autonomous run)**: depth Standard; audience PR reviewer (lead); focus planted-defect localization without global mutation, plus read-only, offline and regression constraints.

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation status. `/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 Are bar, track and phrase slice constructions each defined, including which non-note data a slice keeps? [Completeness, Spec §Clarifications]
- [x] CHK002 Are all per-slice fields (kind, index, label, bars, ticks, track, value, raw, unknown, confidence, deviation, note ids) specified? [Completeness, Spec §FR-001, Data model]
- [x] CHK003 Are the flagging rule, ranking order and tie-break fully specified? [Completeness, Spec §Clarifications]
- [x] CHK004 Is the suggestion text template and its advisory-only status specified? [Completeness, Spec §US2, §Clarifications]

## Requirement Clarity

- [x] CHK005 Is "typical value" defined (median of known slices, minimum count) and is the fixed threshold justified over a scale-based rule? [Clarity, Spec §Clarifications, Research]
- [x] CHK006 Is the confidence formula of a flagged slice explicit? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the normalized versus raw value used for deviation stated? [Clarity, Spec §Clarifications]
- [x] CHK008 Is it clear how metrics that depend on cross-slice context behave on slices (unknown or narrower meaning)? [Clarity, Research]

## Requirement Consistency

- [x] CHK009 Is the song-level value required to equal the registry value, consistent with "no metric definition changes"? [Consistency, Spec §FR-003, §FR-006]
- [x] CHK010 Is the audio-family refusal consistent with MG-269's statement that audio describes the whole render? [Consistency, Spec §US3]
- [x] CHK011 Is the phrase rule the same as MG-266's? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 Does the planted fixture fix bar, track and note identities of the defect so "identifies the planted defect" is objectively checkable? [Measurability, Spec §US1, §SC-001, Research]
- [x] CHK013 Is "without global mutation" measurable (serialization and song-level values byte-identical)? [Measurability, Spec §SC-002]
- [x] CHK014 Is oracle scope defined (which metrics and slice kinds are recomputed independently)? [Measurability, Spec §FR-005, Plan]

## Scenario and Edge Case Coverage

- [x] CHK015 Are empty compositions, single-slice pieces and all-identical slices covered? [Coverage, Spec §US2, §US3]
- [x] CHK016 Are unknown slices excluded from the typical value and from flagging? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Are bars without notes inside the piece represented (listed as slices with unknown or value)? [Edge Case, Gap]

## Non-Functional, Provenance and Constraints

- [x] CHK018 Is read-only behaviour (locks and composition unchanged, suggestions never applied) required? [Constraint, Spec §FR-003, §Assumptions]
- [x] CHK019 Is a performance expectation stated for long pieces? [Non-Functional, Plan §Technical Context]
- [x] CHK020 Are offline / Qt-free / no-new-dependency constraints stated? [Constraint, Spec §Assumptions]
- [x] CHK021 Is the source recorded? [Provenance, Research]

## Regression and Evidence

- [x] CHK022 Is it required that existing metric functions and values stay unchanged (no refactor of the extended computation)? [Regression, Plan, Contract]
- [x] CHK023 Are baseline byte-identity and registry count tied to named gates? [Regression, Spec §FR-006, §SC-003]
- [x] CHK024 Are evidence locations (red phase, gate logs with counts) specified? [Evidence, Gap]

## Notes

- Generated autonomously; all items left unchecked for the lead reviewer.

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, research and docs/metrics/round2-families.md; spot checks of the no-legal-determination wording (MG-270), dBFS-not-loudness limits (MG-269), unchanged composition under localization (MG-272) and holdout isolation (no source/test reference to P031-P040; governance.protocol clean); all items confirmed.
