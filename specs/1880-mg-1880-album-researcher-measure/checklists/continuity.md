# Continuity Report Requirements Checklist: MG-1880

**Purpose**: Requirements quality of the continuity percentiles (reviewer-owned)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement written well; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all nine continuity metrics named by id? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the join declaration the metrics are read under stated? [Completeness, Clarifications]
- [ ] CHK003 Is the value of a metric for an order defined, including the unknown case? [Completeness, Spec §FR-002]
- [ ] CHK004 Are the reported fields (method, orders, seed, rows, statement) listed? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 Is the control set stated as the same set of orders as the sequence baseline, for both methods? [Clarity, Spec §FR-003]
- [ ] CHK006 Is the percentile rule exact, including ties and the self-exclusion in the exhaustive case? [Clarity, Spec §FR-004, Clarifications]
- [ ] CHK007 Is "lower" kept free of any quality direction? [Clarity, Assumptions]

## Requirement Consistency

- [ ] CHK008 Do the scenarios and FR-003 agree on whether the album order is counted among sampled controls? [Consistency, Spec §FR-003]
- [ ] CHK009 Is the placed order (album order, not the proposal) consistent across spec and data model? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 Can SC-001 be checked by an independent recomputation for 3 and 4 tracks? [Measurability, Spec §SC-001]
- [ ] CHK011 Are both planted faults (one control order; a different control set) named? [Measurability, Spec §SC-003]
- [ ] CHK012 Is the byte-identical default measurable? [Measurability, Spec §SC-004]

## Edge Case Coverage

- [ ] CHK013 Are fewer than two measured songs, unknown metric values and unknown control values covered? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [ ] CHK014 Are read-only, offline, deterministic-for-a-seed and no registry rows stated? [Spec §FR-006]
