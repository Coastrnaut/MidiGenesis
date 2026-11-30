# Baseline Requirements Quality Checklist: MG-141 Musical benchmark baseline

**Purpose**: Unit-test the requirements for baseline immutability, reproducibility, audit statistics definitions and the honesty of known gaps
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 Are all recorded fields per song (hash, bars, notes per role, metrics, composite, coverage) enumerated? [Completeness, Spec §FR-001]
- [x] CHK002 Are the per-strategy features defined exactly (bins, units) rather than named generically? [Completeness, Spec §FR-003]
- [x] CHK003 Is the reference song's configuration fully specified? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 Is "restricted to baseline identifiers" defined, including where the frozen identifier lists come from? [Clarity, Spec §FR-004]
- [x] CHK005 Are the redundancy rule (statistic, threshold, minimum jointly known songs) and its handling of unknown values stated? [Clarity, Spec §FR-005, Edge Cases]
- [x] CHK006 Is the near-duplicate rule (profiles, similarity measure, threshold, same-role restriction) stated? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK007 Are "identical regeneration" (SC-002) and the 6-decimal formatting rule consistent for Debug and Release? [Consistency, Spec §SC-002, Clarifications]
- [x] CHK008 Is FR-008 (no engine/metric changes) consistent with parallel round-2 work adding strategies and metrics? [Consistency, Spec §FR-004, FR-008]

## Acceptance Criteria Quality

- [x] CHK009 Can SC-004 (deliberate change detected) be measured with a defined mutation? [Measurability, Spec §SC-004]
- [x] CHK010 Can SC-003 (39/39 classified) be checked against an explicit classification scheme? [Measurability, Spec §FR-005]

## Edge Cases

- [x] CHK011 Are constant metrics, metrics unknown on many songs, and strategies with empty output each given defined handling? [Edge Case, Spec §Edge Cases]

## Honesty and Scope

- [x] CHK012 Does the spec require known gaps to cite measured values and forbid quality judgements? [Coverage, Spec §FR-007, US3]
- [x] CHK013 Are the thresholds identified as reversible defaults rather than validated quality criteria? [Assumption, Spec §Assumptions]

## Notes

- Reviewer pass 2026-11-30 (autonomous, owner instruction "use best judgement"): CHK002, CHK004 and CHK010 were gaps; spec amended (FR-003 exact bins, FR-004 source of frozen identifier lists, FR-005 classification uses category and the stated normalisation instead of a "better" direction). All 13 items satisfied.
