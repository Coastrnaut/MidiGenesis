# Failure Handling and Atomicity Checklist: Deep-path archive export works or refuses up front

**Purpose**: Unit tests for the requirements of MG-1282
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Are all paths the export writes (staging, partial file, target, manifest) included in the depth rule? [Completeness, Spec §FR-001, plan Summary]
- [x] CHK002 Is the refusal code, message content and exit class specified? [Completeness, Spec §FR-002, §FR-004]
- [x] CHK003 Is "nothing left behind" defined for both the target folder and the temporary folder? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 Is the limit stated as a number with its comparison (at or over 259 refuses)? [Clarity, Spec §FR-001]
- [x] CHK005 Is the platform scope (Windows only; never refuse elsewhere) explicit? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK006 Is refusal chosen consistently over the long-path alternative in spec, clarifications and research? [Consistency, Spec §Clarifications, research.md]
- [x] CHK007 Are unchanged successful exports (FR-006) consistent with the staging-location fix? [Consistency, Spec §FR-006, research.md]

## Acceptance Criteria Quality

- [x] CHK008 Are the planted depths (about 130 characters, TEMP equally deep) and the expected outcomes stated? [Measurability, Spec §Clarifications, §SC-001]
- [x] CHK009 Is archive equality defined so it can be compared (manifest entries with a fixed clock)? [Measurability, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK010 Is the deep-target/short-temp case (works) separated from the both-deep case (refuses)? [Coverage, Spec §US1]
- [x] CHK011 Is the guarantee for later steps (no path-length failure after a passed check) stated? [Coverage, Spec §FR-004]
- [x] CHK012 Is the existing staging-cleanup behaviour on other failures stated as unchanged? [Edge Case, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
