# Album Findings and Arc Rank Checklist: Located album findings and order ties

**Purpose**: Unit tests for the requirements of the album findings command and the arc rank (reviewer, standard depth)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it is not implementation progress.

## Requirement Completeness

- [x] CHK001 - Are the three finding kinds and the existing check each comes from all named? [Completeness, Spec §FR-002..FR-005]
- [x] CHK002 - Are the subject fields of each kind (motif occurrence fields, palette rule fields, pair spans) listed? [Completeness, Spec §FR-003..FR-005]
- [x] CHK003 - Is the reprise rule (first track with a whole use states the motif; later whole uses are reprises) defined? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the added arc fields (rank, ties, tie statement) and when they appear specified? [Completeness, Spec §FR-007, Clarifications]
- [x] CHK005 - Is AC-1's disposition (met elsewhere, no test) stated with the features that meet it? [Completeness, Spec §FR-012]

## Requirement Clarity

- [x] CHK006 - Is "seam" defined, including the first track and the one-track album? [Clarity, Spec §FR-002, §FR-006a]
- [x] CHK007 - Is "whole use" defined (type not fragmented) with its source? [Clarity, Spec §FR-004]
- [x] CHK008 - Is the rank defined as competition ranking with a formula, and ties with the album-order exclusion rule? [Clarity, Spec §FR-007]
- [x] CHK009 - Is "identical tracks" defined in terms of what the profiles read? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK010 - Is the near-duplicate source (guard after masking) consistent with "a reprise is never a duplicate"? [Consistency, Spec §FR-005, §US1]
- [x] CHK011 - Are the unchanged-output promises (FR-008) consistent with the always-present rank fields (Clarifications)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-004 objectively countable (exact counts, byte identity, equality of four values)? [Measurability, Spec §SC]
- [x] CHK013 - Does each AC fail condition of the ledger map to a planted fault the tests must reject? [Traceability, Gap]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are not-measured tracks, an empty bible and fragmented occurrences covered? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the sampled-orders case (more than 8 tracks) for rank and ties covered? [Coverage, Clarifications]
- [x] CHK016 - Is the no-profile arc report's behaviour stated? [Coverage, Spec §FR-008]

## Non-Functional and Constraints

- [x] CHK017 - Are advisory/read-only, determinism, offline, no spend and no metric registry row stated? [Spec §FR-009..FR-011]
- [x] CHK018 - Is a time bound for the command stated? [Non-Functional, Plan §Technical Context]
- [x] CHK019 - Are the evidence (test names and their pass lines) named? [Traceability, Plan, Quickstart]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
