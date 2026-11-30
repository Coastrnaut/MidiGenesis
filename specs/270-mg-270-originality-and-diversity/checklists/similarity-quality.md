# Similarity Quality Checklist: MG-270 Originality and diversity

**Purpose**: Unit tests for the requirements text of fingerprint matching and batch diversity.
**Created**: 2026-11-30
**Defaults (autonomous run)**: depth Standard; audience PR reviewer (lead); focus synthetic overlap fixtures, no-legal-conclusion wording, provenance and offline constraints.

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation status. `/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 Are the fingerprint unit, step, interval clamp and rhythm-class rule fully specified? [Completeness, Spec §Clarifications]
- [x] CHK002 Are similarity, distance and containment defined, including their unknown conditions? [Completeness, Spec §Clarifications, §FR-001]
- [x] CHK003 Are duplicate rate, nearest-neighbor distance (per item, mean, minimum) and coverage all defined with denominators? [Completeness, Spec §FR-002]
- [x] CHK004 Is the content of a located match (track, start, end, note identities) specified? [Completeness, Data model]

## Requirement Clarity

- [x] CHK005 Is "tempo invariant" made precise (tempo map changes and uniform scaling of note values), and is what it does NOT cover (rubato, non-uniform rhythm changes) stated? [Clarity, Spec §Clarifications, Research]
- [x] CHK006 Is the strict coverage ball justified and its difference from the published k-NN definition explained? [Clarity, Spec §Clarifications, Research]
- [x] CHK007 Is the duplicate threshold value and its configurability stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 Is the relationship to the existing MG-085 screening stated consistently (unchanged, separate API)? [Consistency, Spec §FR-007, Research]
- [x] CHK009 Is "no registry change" consistent across spec success criteria and plan? [Consistency, Spec §SC-003, Plan]
- [x] CHK010 Is the disclaimer wording requirement consistent between FR-004 and SC-004? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 Does every synthetic overlap fixture have an exact expected similarity (1, 7/31, 0) derivable by hand? [Measurability, Spec §US1, Research]
- [x] CHK012 Are the batch fixture values (duplicate rate 2/5, coverage 1/3) derivable from the fixture description alone? [Measurability, Spec §US2]
- [x] CHK013 Is oracle independence defined (exact unit tuples, not hashes; own fingerprinting) with comparison tolerance? [Measurability, Spec §FR-006, Contract]

## Scenario and Edge Case Coverage

- [x] CHK014 Are short pieces, drums-only pieces, a batch of one and fewer than two references each mapped to unknown outcomes? [Coverage, Spec §US3]
- [x] CHK015 Are intra-piece repetition (set semantics) and polyphonic tracks (skyline per track) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Are accidental matches of common figures between independent pieces acknowledged as a limitation? [Assumption, Research]

## Non-Functional, Provenance and Constraints

- [x] CHK017 Is the offline rule explicit: references in memory only, nothing fetched, cached or written? [Constraint, Spec §FR-003, §Clarifications]
- [x] CHK018 Are accepted provenance tags enumerated and the refusal error named? [Security, Spec §Clarifications]
- [x] CHK019 Is the no-legal-conclusion requirement stated as an absence of verdict fields as well as a disclaimer? [Compliance, Spec §FR-004, §Assumptions]
- [x] CHK020 Are fixtures required to be original synthetic material (no copied melodies)? [Provenance, Spec §Assumptions]
- [x] CHK021 Is a performance bound stated for batch analysis size? [Non-Functional, Plan §Technical Context]
- [x] CHK022 Are lock invariants addressed (read-only analysis)? [Constraint, Spec §Assumptions]

## Regression and Evidence

- [x] CHK023 Is byte-identity of the 39 baseline values and the registry count tied to named gates? [Regression, Spec §FR-007, §SC-003]
- [x] CHK024 Are evidence locations (red phase, gate logs with counts) specified? [Evidence, Gap]

## Notes

- Generated autonomously; all items left unchecked for the lead reviewer.

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, research and docs/metrics/round2-families.md; spot checks of the no-legal-determination wording (MG-270), dBFS-not-loudness limits (MG-269), unchanged composition under localization (MG-272) and holdout isolation (no source/test reference to P031-P040; governance.protocol clean); all items confirmed.
