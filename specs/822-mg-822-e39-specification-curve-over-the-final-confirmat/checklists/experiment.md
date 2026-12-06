# Experiment + Recorded-data Requirements Quality Checklist: E39 (MG-822)

**Purpose**: Unit tests for the requirements of a registered descriptive experiment over stored and recorded data.
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the criterion met in spec.md, plan.md or contracts/. Reviewed by the group agent on
2026-12-06 (autonomous run).

## Preregistration

- [x] CHK001 Is the frozen entry named with its sha256 and is running it unchanged required? [Completeness, Spec §FR-001]
- [x] CHK002 Is the set of primaries defined by a frozen source, read and never chosen after results? [Clarity, Spec §FR-002, Clarifications Q2]
- [x] CHK003 Are the choice dimensions and their levels tied to the frozen entry, with non-applicable ones skipped and listed? [Completeness, Spec §FR-004]
- [x] CHK004 Is every difference between the frozen design and the validated tooling recorded as a deviation before any run? [Consistency, Plan §Deviations D1, D2]
- [x] CHK005 Does the plan's registered-analysis table cover every E39 field (primaries, dimensions, sampling, primary, secondaries, controls, exclusions, weight)? [Traceability, Plan §Registered analysis]

## Outcome and falsifier

- [x] CHK006 Are the outcome classes stated, including which do not apply to a descriptive entry? [Completeness, Spec §FR-010]
- [x] CHK007 Is the void condition (mislabelled control) specified with its recorded outcome? [Clarity, Spec §FR-007, §FR-010]
- [x] CHK008 Are the robust/mixed/fragile thresholds quantified? [Measurability, Spec §FR-005]
- [x] CHK009 Is it stated that E39 reports no p-value as its result, enters no family and never rewrites frozen outcomes or Holm p? [Consistency, Spec §FR-006, Clarifications Q4]
- [x] CHK010 Is the treatment of incomputable specifications defined so it cannot inflate robustness? [Edge Case, Spec §Edge Cases, Research R3]
- [x] CHK011 Are the zero-estimate and not-estimable-source cases defined? [Edge Case, Spec §Edge Cases]

## Data and recorded LLM evidence

- [x] CHK012 Is it required that only stored raw data are re-analysed, each hash-checked against its source manifest? [Completeness, Spec §FR-003]
- [x] CHK013 Is the per-primary `not_run` path for missing or mismatching raw data specified, separate from the whole-entry `not_run` blocker? [Clarity, Spec US1/AC3, §FR-008]
- [x] CHK014 Is recorded LLM data handled as recorded (model and date labels, intention-to-treat vs per protocol as one dimension)? [Coverage, Spec §Edge Cases, §FR-009]
- [x] CHK015 Is the offline, 0 USD, no-provider rule stated, with the mock arm only a pipeline check? [Non-Functional, Spec §FR-009, Clarifications Q5]

## Records and reproducibility

- [x] CHK016 Are the manifest fields named (evidence source commit, preset, compiler version, seeds, fixture-set hash, registry hash, script sha256)? [Completeness, Spec §FR-008]
- [x] CHK017 Are seeds and sampling above 512 specified? [Clarity, Spec §Edge Cases, Plan §Registered analysis]
- [x] CHK018 Is the run order (after MG-769 and every listed primary) and the pre-build-on-planted-tables rule stated? [Dependency, Spec §Run hold]
- [x] CHK019 Is the acceptance test named with its expected count? [Measurability, Spec §SC-004]
- [x] CHK020 Are null or contrary source results included like supporting ones (no selection)? [Coverage, Spec §FR-002, US1/AC1]

## Notes

- Review fix: CHK006 was unmet (no outcome classes in the spec); FR-010 added.
