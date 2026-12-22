# Markov Comparison Requirements Checklist: MG-2288

**Purpose**: Requirements quality for the motif comparison output
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Are both models defined exactly (training data, order, provenance)? [Spec §FR-002]
- [x] CHK002 Is the source of a motif's pitches defined for both cases (notes present, degrees only)? [Spec §FR-003]
- [x] CHK003 Are every row field and its null reasons listed? [Spec §US1, data-model.md]
- [x] CHK004 Is the rule for `closer_to`, including the tie band, specified? [Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Is the score formula (mean log2, smoothing, first interval) unambiguous? [Spec §FR-004, Clarifications]
- [x] CHK006 Is "the song's melody line" tied to an existing, named source? [Spec §Clarifications]
- [x] CHK007 Is "leave the motif out" defined, including how gaps are handled? [Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 Do the `source` values agree between the key entity and the data model? [Spec §Key Entities, data-model.md]
- [x] CHK009 Is the baseline the same sequences the strategies train on, with the strategies left byte-identical? [Spec §FR-002, plan.md]

## Acceptance Criteria Quality

- [x] CHK010 Do the planted motifs give a predictable, stated outcome for each model? [Spec §US1 Independent Test, SC-001]
- [x] CHK011 Is byte-identity of the default output required? [Spec §US1 scenario 4, SC-002]

## Edge Cases and Scope

- [x] CHK012 Are one-note motifs, songs without motifs, and too-short project melodies covered? [Spec §Edge Cases, US1 scenarios 2-3]
- [x] CHK013 Is it stated that no registry row, metric value or CHART input changes and nothing is generated? [Spec §FR-005, Edge Cases]
- [x] CHK014 Is the reading of "evaluate output" as analyze recorded as an assumption? [Spec §Assumptions]

## Notes

- Reviewed 2026-12-22; the `closer_to` rule, a shared vocabulary and the `melody` source value were added during review.
