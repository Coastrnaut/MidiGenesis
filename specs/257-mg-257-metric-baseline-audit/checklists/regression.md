# Regression & Integrity Checklist: MG-257 Metric baseline audit

**Purpose**: Unit tests for the requirements text covering baseline freezing, renaming protection, schema versioning and evidence.
**Created**: 2026-11-30
**Defaults (autonomous run)**: depth Standard; audience PR reviewer; focus regression integrity + versioned schema.

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is complete.

## Requirement Completeness

- [x] CHK001 Are all registry fields required for every baseline metric enumerated (formula, units, direction, target range, scope, confidence, unknown conditions, kind, overlap, fixture)? [Completeness, Spec §FR-001]
- [x] CHK002 Is it specified which returned quantities are frozen (value, confidence, unknown flag) and which are not (explanation text)? [Completeness, Spec §Assumptions]
- [x] CHK003 Are the reference fixtures named and their coverage of unknown paths (empty, single note, drums-only) required? [Completeness, Spec §FR-004, Edge Cases]
- [x] CHK004 Is the content of the baseline report and the machine-readable export defined? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 Is "descriptor" vs "conformance/preference" defined with a decision rule rather than examples only? [Clarity, Spec §US1]
- [x] CHK006 Are the overlap classes defined with distinct, non-overlapping meanings? [Clarity, Spec §FR-008]
- [x] CHK007 Is "byte-identical" defined with respect to numeric rendering precision and line endings? [Clarity, Spec §Clarifications, Edge Cases]

## Requirement Consistency

- [x] CHK008 Is FR-010 (round-1 list stays 39) consistent with FR-003 (count includes later metrics)? [Consistency, Spec §FR-003, §FR-010]
- [x] CHK009 Do the success criteria and the clarification on Debug/Release divergence agree on what counts as failure vs blocker? [Consistency, Spec §SC-002]

## Acceptance Criteria Quality

- [x] CHK010 Can "no silent renaming" be objectively demonstrated by a planted rename that must be detected and named? [Measurability, Spec §US2, §SC-003]
- [x] CHK011 Is the staleness condition for the generated report measurable (zero differences after regeneration)? [Measurability, Spec §SC-004]

## Scenario & Edge Case Coverage

- [x] CHK012 Are requirements stated for the Qt-free core-only build running the same regression guard? [Coverage, Spec §FR-006]
- [x] CHK013 Is the procedure for an intended baseline change (new ID, schema bump) specified so the guard is not bypassed silently? [Coverage, Spec §FR-011]
- [x] CHK014 Are requirements defined for the case where the reference song generator changes upstream? [Edge Case, Spec §Assumptions]

## Non-Functional, Dependencies & Evidence

- [x] CHK015 Is a runtime bound stated for the regression check so it stays usable in Debug CI? [Gap, Plan §Technical Context]
- [x] CHK016 Is the dependency divergence from MG-256 recorded? [Dependency, Spec §Assumptions]
- [x] CHK017 Are evidence expectations (red-phase build log, native Debug/Release and core preset logs) traceable to the constitution's gate? [Traceability, Constitution §V]
- [x] CHK018 Is the statement that metrics are estimates and not taste explicitly required in user-facing output? [Coverage, Spec §FR-009]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead reviewer pass 2026-11-30 (autonomous, owner instruction "use best judgement"): items reviewed against spec.md, docs/metrics/round2-families.md (non-redundancy rationale per metric), docs/metrics/baseline-audit.md, the frozen fixture tests/fixtures/metrics/baseline_v1.txt and its guards, and the independent oracle (oracle.metric_families, 126/126 values agree). Target ranges remain advisory until MG-273 calibration.
