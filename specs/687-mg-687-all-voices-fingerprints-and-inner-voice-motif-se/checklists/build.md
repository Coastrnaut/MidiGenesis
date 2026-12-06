# Build Readiness Checklist: All-voices fingerprints and inner-voice motif search

**Purpose**: Unit tests for the requirements of MG-687 (detector coverage, unchanged top voice, determinism, Qt-free, tests) before implementation
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Is the voice-split rule defined for every case (distinct pitches per onset, duplicates, varying voice counts, cap, zero-duration notes)? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK002 - Are the fields of every reported occurrence listed, including track index and voice? [Completeness, Spec §FR-002, contracts/motif-search-report.md]
- [x] CHK003 - Are the refusal codes of the search stated? [Completeness, Spec §Edge Cases]
- [x] CHK004 - Is the set of tracks searched (pitched rule) defined consistently with MG-680? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK005 - Is "top-voice results unchanged" defined as a field-by-field comparison with a named reference for both the detector and the fingerprint? [Clarity, Spec §FR-004, §FR-007]
- [x] CHK006 - Is "found" for an inner-voice planting defined (type set, labelled track, start inside the labelled window)? [Clarity, Spec §US1 scenario 3]
- [x] CHK007 - Is the de-duplication key across voice lines stated? [Clarity, Spec §FR-003]
- [x] CHK008 - Is the output order of occurrences fully specified? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK009 - Do the Clarifications (opt-in `all`, default `top`) agree with FR-006..FR-008 and User Story 2? [Consistency]
- [x] CHK010 - Is the source-overlap rule consistent with MG-680 and stated for voices other than the source's? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 - Are the success criteria counted (100% of plantings, 2 of 2 hand-built, byte-identical reruns)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK012 - Are the two named CTest checks and what each covers stated? [Measurability, Spec §FR-010]
- [x] CHK013 - Is a negative control required for the planted-set positives? [Coverage, Spec §US1 scenario 4]

## Scenario and Edge Case Coverage

- [x] CHK014 - Is the monophonic case (all mode equals top mode) covered? [Coverage, Spec §US3 scenario 3]
- [x] CHK015 - Is the near-duplicate (batch) path required to use the same fingerprints, with no second rule? [Coverage, Spec §FR-008]

## Non-Functional Requirements

- [x] CHK016 - Are Qt-free, offline, deterministic and zero-provider constraints stated? [Non-Functional, Spec §FR-009, Clarifications]
- [x] CHK017 - Is a run-time bound for the checks stated? [Non-Functional, plan.md Technical Context]

## Dependencies and Assumptions

- [x] CHK018 - Are the oracle sources named and independent of the search (construction labels, hand-built songs)? [Assumption, Spec §Assumptions, research.md R4]
- [x] CHK019 - Are the later consumers (MG-703, MG-720, MG-743) and the excluded originality screen named so scope is bounded? [Dependency, Spec §Assumptions]
- [x] CHK020 - Is the limitation of pitch-rank voice separation (crossing voices) documented? [Assumption, research.md R1]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
