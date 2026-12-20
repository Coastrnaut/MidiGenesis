# Metric Catalogue Requirements Checklist: coordination descriptors (MG-2051)

**Purpose**: Unit tests for the requirements of the four new catalogue ids
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are formula, units, raw-to-normalized mapping and unknown rule stated for each of the four ids? [Completeness, Spec §FR-001..FR-004, Data Model]
- [ ] CHK002 Is the chance reference (whole-bar circular shift) defined including bars of unequal length? [Completeness, Spec §FR-001, §Clarifications]
- [ ] CHK003 Is the onset window w (PPQ/8) and the role of drums (B only, never A) stated? [Completeness, Spec §FR-001]
- [ ] CHK004 Is the PPM model fully specified (orders, escape method, order -1 alphabet, online training)? [Completeness, Spec §FR-003, §Clarifications]
- [ ] CHK005 Are the early and late quarters defined on bars with the rounding rule? [Completeness, Spec §Clarifications]
- [ ] CHK006 Is the hierarchy block comparison (Jaccard of (offset, pitch), threshold 0.9, non-adjacent) fully defined? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK007 Is the song-level aggregation over part pairs (mean, ordered vs unordered pairs) stated? [Clarity, Spec §Clarifications]
- [ ] CHK008 Is "doubt" defined in catalogue terms (card text, relation cells)? [Clarity, Spec §FR-005, Contract]
- [ ] CHK009 Is "predictability = -late IC" placed (explanation, not a separate id)? [Clarity, Contract]

## Requirement Consistency

- [ ] CHK010 Are the unknown thresholds identical in spec, data model and contract (8 onsets, 2 bars, 32 lead notes, 8 bars)? [Consistency]
- [ ] CHK011 Does the lead line used for surprise match the melody metrics' lead line? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [ ] CHK012 Are planted known answers measurable (excess > 0, |excess| < 0.05, overlap 0, 1/3, 1, depth >= 1, depth 0)? [Measurability, Spec §US1..US4]
- [ ] CHK013 Is the identity criterion measurable against a named base recording? [Measurability, Spec §SC-003]

## Edge Cases

- [ ] CHK014 Are drums-only, single-part and silent-bar inputs covered with an unknown reason? [Edge Case, Spec §Edge Cases]

## Scope and Dependencies

- [ ] CHK015 Is CHART, lock and weight-profile exclusion explicit? [Scope, Spec §FR-006]
- [ ] CHK016 Is the research ruling cited as the formula source and the PPM literature as concept only? [Traceability, Plan §Constitution Check]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
