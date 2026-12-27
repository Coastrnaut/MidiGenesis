# Continuity Report Requirements Checklist: MG-1880

**Purpose**: Requirements quality of the continuity percentiles (reviewer-owned)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement written well; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all nine continuity metrics named by id? [Completeness, Spec §FR-001]
- [x] CHK002 Is the join declaration the metrics are read under stated? [Completeness, Clarifications]
- [x] CHK003 Is the value of a metric for an order defined, including the unknown case? [Completeness, Spec §FR-002]
- [x] CHK004 Are the reported fields (method, orders, seed, rows, statement) listed? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 Is the control set stated as the same set of orders as the sequence baseline, for both methods? [Clarity, Spec §FR-003]
- [x] CHK006 Is the percentile rule exact, including ties and the self-exclusion in the exhaustive case? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK007 Is "lower" kept free of any quality direction? [Clarity, Assumptions]

## Requirement Consistency

- [x] CHK008 Do the scenarios and FR-003 agree on whether the album order is counted among sampled controls? [Consistency, Spec §FR-003]
- [x] CHK009 Is the placed order (album order, not the proposal) consistent across spec and data model? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 Can SC-001 be checked by an independent recomputation for 3 and 4 tracks? [Measurability, Spec §SC-001]
- [x] CHK011 Are both planted faults (one control order; a different control set) named? [Measurability, Spec §SC-003]
- [x] CHK012 Is the byte-identical default measurable? [Measurability, Spec §SC-004]

## Edge Case Coverage

- [x] CHK013 Are fewer than two measured songs, unknown metric values and unknown control values covered? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [x] CHK014 Are read-only, offline, deterministic-for-a-seed and no registry rows stated? [Spec §FR-006]
