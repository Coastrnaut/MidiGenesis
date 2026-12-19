# Presentation Requirements Checklist: MG-2034

**Purpose**: Unit tests for the requirements of the section reports, artifact contracts and threshold text
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it is not implementation progress.

## Completeness

- [x] CHK001 Are the three segmentation sources and when each applies stated? [Completeness, Spec §FR-001]
- [x] CHK002 Are the per-pair contributions named, including the register case without pitched onsets? [Completeness, Spec §FR-001]
- [x] CHK003 Are excluded and tied sections defined with exact rules? [Completeness, Spec §FR-003, §Clarifications]
- [x] CHK004 Is the artifact kind list fixed, with the unlisted-kind behaviour? [Completeness, Spec §FR-004]
- [x] CHK005 Is what canonical_notes compares (and ignores) stated? [Completeness, Spec §FR-005]

## Clarity

- [x] CHK006 Is the extra-decimals rule for the threshold text exact, including the 6-decimal cap? [Clarity, Spec §FR-006]
- [x] CHK007 Are below, at and above defined for the threshold relation? [Clarity, Spec §FR-006]

## Consistency

- [x] CHK008 Do the reports require equality with the metric values they explain? [Consistency, Spec §FR-002, §FR-003]
- [x] CHK009 Is it stated that metric values, ids, registry and CHART do not change? [Boundary, Spec §FR-007]

## Acceptance

- [x] CHK010 Is each acceptance item tied to its named test with exact planted cases? [Traceability, Spec §User Stories]
- [x] CHK011 Are the success criteria countable (2 of 2, 3 of 3, ...)? [Measurability, Spec §Success Criteria]

## Edge cases

- [x] CHK012 Are silent segments, missing chord maps and too-short songs addressed? [Coverage, Spec §Edge Cases]
