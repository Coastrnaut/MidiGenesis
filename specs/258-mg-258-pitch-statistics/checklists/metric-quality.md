# Metric Quality Checklist: MG-258 Pitch statistics

**Purpose**: Unit tests for the requirements text of the pitch metric family.
**Created**: 2026-11-30
**Defaults (autonomous run)**: depth Standard; audience PR reviewer; focus analytic correctness + non-redundancy.

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation status.

## Requirement Completeness

- [x] CHK001 Is every one of the six metrics specified with formula, raw units, normalization, unknown rule and confidence rule? [Completeness, Spec §FR-001..FR-004, Data model]
- [x] CHK002 Is the monophonic/line policy for transition-based metrics documented? [Completeness, Spec §Clarifications]
- [x] CHK003 Is the binning (octave bands) and weighting of the register histogram stated, including smoothing (none)? [Completeness, Research]

## Requirement Clarity

- [x] CHK004 Is "pitched" defined (drum/percussion exclusion)? [Clarity, Spec §Assumptions]
- [x] CHK005 Is the section membership rule for notes (onset in bar span) unambiguous? [Clarity, Spec §Clarifications]
- [x] CHK006 Are normalization constants (60, log2 12, 48) justified rather than arbitrary? [Clarity, Research]

## Requirement Consistency

- [x] CHK007 Is the single-note behaviour consistent between spec user story 3 and the clarification on unknown? [Consistency, Spec §US3, §Clarifications]
- [x] CHK008 Do the overlap classes in the data model agree with the non-redundancy statements of FR-006? [Consistency, Data model, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK009 Are analytic expected values given with tolerance and with the hand arithmetic behind them? [Measurability, Spec §US1, §SC-001]
- [x] CHK010 Is the transposition matrix (fixtures x intervals x metrics) fully enumerated, including which metric is octave-only invariant? [Measurability, Spec §SC-002]
- [x] CHK011 Is the oracle's comparison tolerance and fixture set specified? [Measurability, Spec §SC-005]

## Scenario & Edge Case Coverage

- [x] CHK012 Are empty, drums-only, single-note, zero-duration and empty-section cases each assigned a defined outcome? [Coverage, Spec §Edge Cases]
- [x] CHK013 Is the behaviour of the two-composition register distance defined when one input has no pitched notes? [Edge Case, Spec §US2]

## Non-Functional, Dependencies & Assumptions

- [x] CHK014 Is a cost bound stated for computing the family on the 160-bar reference song? [Gap, Plan §Performance]
- [x] CHK015 Is it stated that target ranges are advisory and that values are not taste judgements? [Assumption, Spec §Assumptions]
- [x] CHK016 Is preservation of the 39 baseline values an explicit, testable requirement? [Traceability, Spec §FR-007, §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead reviewer pass 2026-11-30 (autonomous, owner instruction "use best judgement"): items reviewed against spec.md, docs/metrics/round2-families.md (non-redundancy rationale per metric), docs/metrics/baseline-audit.md, the frozen fixture tests/fixtures/metrics/baseline_v1.txt and its guards, and the independent oracle (oracle.metric_families, 126/126 values agree). Target ranges remain advisory until MG-273 calibration.
