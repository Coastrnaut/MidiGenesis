# Stochastic Phrase Design Requirements Quality Checklist: MG-241

**Purpose**: Unit tests for the MG-241 requirements (completeness, clarity, consistency, measurability, coverage)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

Defaults (no interactive answers in this autonomous run): depth standard; audience lead reviewer; focus original fixtures / no corpus and sampler verifiability, then locks, offline, regression.

## Original Fixtures, No Corpus

- [x] CHK001 - Are all weights, rules and probabilities enumerated in the requirements (not left to implementation)? [Completeness, Spec §Clarifications Q2]
- [x] CHK002 - Is "no learned or commercial corpus" stated as a verifiable requirement (no data files, all constants listed)? [Measurability, Spec §FR-010]
- [x] CHK003 - Is it stated where each fixture came from (hand-written for this feature) and that none is derived from existing music? [Provenance, research.md]

## Sampler Verifiability

- [x] CHK005 - Is the infeasible case specified with a typed error and an example that triggers it? [Coverage, Spec §US3]
- [x] CHK006 - Are statistical acceptance tolerances, sample sizes and the fixed seed policy stated for every probability claim? [Measurability, Spec §Clarifications Q3]
- [x] CHK007 - Are exact (non-statistical) checks preferred and listed where they exist (finite language, supports, step sizes)? [Consistency, Spec §Clarifications Q3]

## Musical Mappings

- [x] CHK008 - Does each strategy state an exact structural rule readable from its notes? [Clarity, Spec §US2]
- [x] CHK009 - Are truncation rules (span end, bar lines) specified for renewal and duration-conditioned lines? [Edge Case, Spec §Edge Cases]
- [x] CHK010 - Is the grammar anchor and register bound specified, including the minimum number of scale positions? [Clarity, Spec §Clarifications Q4]
- [x] CHK011 - Is it documented which aspects of each strategy are meaningful and which arbitrary? [Honesty, research.md]

## Licence, Locks, Offline

- [x] CHK014 - Is it stated that context chords are only read and that no network access occurs? [Coverage, Spec §Edge Cases, §FR-010]
- [x] CHK015 - Are added sources recorded with verification level and limitations? [Completeness, research.md]

## Regression and Distinctness

- [x] CHK016 - Are comparator strategies named and "fails" defined for FR-009? [Measurability, Spec §FR-009]
- [x] CHK017 - Are catalog growth, append-only ids and unchanged baseline fingerprints stated as acceptance? [Completeness, Spec §SC-003]
- [x] CHK018 - Are the evaluation contexts and seed count for SC-002 specified? [Clarity, Spec §SC-002]

## Notes

- `/speckit-implement` reads this checklist but never changes markers; the lead reviewer owns them.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked that all weights are listed constants (no corpus), exact checks preferred over statistical ones. The constrained first-order line (`sp_constrained_first_order`) and its successor-model helpers were withdrawn on 2026-11-30 by owner decision; the feature delivers four strategies.
