# Requirements Quality Checklist: MG-2651 development checks report

**Purpose**: Unit tests for the requirements of the checks report
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it is not an implementation status.

## Requirement Completeness

- [x] CHK001 Is it stated that MG-680's detector, types and report stay unchanged? [Completeness, Spec §FR-005]
- [x] CHK002 Are all label fields and every mismatch name listed? [Completeness, Spec §FR-001]
- [x] CHK003 Is a "whole hit" defined (not fragmented, not the source)? [Completeness, Spec §FR-002]
- [x] CHK004 Are the claim block's fields and its refusal defined? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Is "at the labelled place" defined, including which finding is read? [Clarity, Spec §Clarifications]
- [x] CHK006 Are within-album and across-album false hits and their denominators defined? [Clarity, Spec §FR-002]
- [x] CHK007 Are the chance pattern rules (steps, range, rhythm, count, seed) quantified? [Clarity, Spec §FR-003]
- [x] CHK008 Is the inversion rule (mirror axis, timing) stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK009 Do US2 and FR-002 agree that an empty group has a null rate? [Consistency]
- [x] CHK010 Does the inversion class stay apart from MG-680's eight types in both US5 and FR-005? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK011 Are refused motifs, songs without pitched tracks and out-of-range inversions covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the source passage excluded from hits? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is determinism under the same seed a stated requirement? [Coverage, Spec §US3]

## Non-Functional and Dependencies

- [x] CHK014 Are offline, Qt-free and no-metric-registry rules stated? [Non-Functional, Spec §FR-006]
- [x] CHK015 Are the relations to MG-687 and MG-703 recorded? [Dependency, Spec §Assumptions]
- [x] CHK016 Can each success criterion be checked by named tests or plants? [Measurability, Spec §SC-001..003]

## Notes

- `/speckit-implement` reads this checklist's state; it does not change the markers.
