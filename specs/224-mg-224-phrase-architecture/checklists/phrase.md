# Phrase Requirements Quality Checklist: MG-224 Phrase architecture

**Purpose**: Unit tests for the phrase-architecture requirements (lengths, cadences, material relations, elision/truncation, distinctness, baseline)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned; `[x]` = reviewer judged the criterion satisfied. Autonomous defaults: depth Standard, audience PR reviewer.

## Requirement Completeness

- [x] CHK001 Is the unit layout of every structure specified for every unit size, including unit size 1? [Completeness, Spec §Clarifications]
- [x] CHK002 Are phrase lengths and cadence types listed for all eight structures? [Completeness, Spec §US1]
- [x] CHK003 Are all material relations (repeat, sequence, restart, return, extension) enumerated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 Is "approached by step" defined in scale steps? [Clarity, Spec §FR-003]
- [x] CHK005 Is the duration of elided versus non-elided cadence notes defined? [Clarity, Spec §FR-003]
- [x] CHK006 Is the octave choice of cadence notes defined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 Are plan totals in the acceptance scenario consistent with the clarified unit layouts and the contract formula? [Consistency]
- [x] CHK008 Is the "contrasting consequent" definition consistent with the compound-period restart rule? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK009 Are the plan-table and signature-distinctness criteria countable? [Measurability, Spec §SC-001, SC-002]
- [x] CHK010 Is the predicate matrix defined against named existing strategies? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK011 Are clipping, non-4/4 metres, missing harmony and missing tonic/dominant pitch addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is behaviour for unit sizes outside 1..4 specified? [Coverage, Spec §US1]

## Dependencies, Non-Functional and Provenance

- [x] CHK013 Is it explicit that cadences are melodic and harmony is out of scope? [Assumption, Spec §Assumptions]
- [x] CHK014 Are baseline and earlier round-2 fixture preservation stated? [Spec §FR-006]
- [x] CHK015 Is provenance limited to concepts? [Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
