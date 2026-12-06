# Experiment and Recorded-Data Requirements Checklist: MG-803 (E47)

**Purpose**: Requirements-quality review against the preregistered entry E47 and the recorded-data rules
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; `/speckit-implement` reads but never changes markers.

## Fidelity to the registered entry

- [x] CHK001 - Is the primary metric (per-song recall at 0.15 minus the random-locator expectation over the song's planted pairs) stated as in E47? [Consistency, Spec §FR-002]
- [x] CHK002 - Are the test (one-sided exact Wilcoxon over 24 song differences), the shift estimate and its bootstrap (10,000, seed 20261203) specified? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the pre-named fallback (exact sign test on the same differences) and when it applies stated? [Completeness, Spec §Edge Cases]
- [x] CHK004 - Are all E47 secondaries listed (per-class recall, persistence, size, baseline per class, guard arm, threshold ablation, mock carry-through, RT-C05-1 with its 0.25 rule)? [Completeness, Spec §FR-004]
- [x] CHK005 - Is the exploratory BH family named and is it stated that secondaries never move a claim? [Clarity, Spec §US2, §FR-004]
- [x] CHK006 - Is the outcome mapping (support, null, contrary, not_estimable) defined consistently with the entry's support predicate and contrary rule? [Consistency, Spec §FR-003]
- [x] CHK007 - Is it stated that Holm in family C04-R3 is applied once elsewhere (R6-090) and the entry records its raw p only? [Clarity, Spec §FR-003]
- [x] CHK008 - Is the MDE at the achieved n required in the result, with how it is stated? [Measurability, Spec §FR-002, §FR-003]
- [x] CHK009 - Is every departure from the entry's wording (exact baseline instead of 1,000 permutations) named as a declared deviation? [Consistency, Spec §FR-005]

## Data and pinning

- [x] CHK010 - Are the units (24 songs x 6 classes x 2 sizes) and the seed used per song defined? [Clarity, Spec §FR-001]
- [x] CHK011 - Is the fault-to-metric mapping pinned with its location and hash, and is the behaviour on a changed mapping defined? [Completeness, Clarifications Q3, Spec §FR-009]
- [x] CHK012 - Is the handling of skipped pairs (short song, no eligible place) and songs with no scored pair specified without exclusion on a metric value? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the relation between the entry's studio step (`studio lab plant`) and the command actually called documented? [Assumption, Spec §Assumptions]

## Process and safety

- [x] CHK014 - Is product access restricted to named studio commands? [Completeness, Spec §FR-001]
- [x] CHK015 - Are offline, 0 USD, no provider, no recorded LLM data and the mock arm's status stated? [Completeness, Clarifications Q1, Q4, Spec §SC-003]
- [x] CHK016 - Is the optional LLM critic arm kept outside pass with the owner-cap condition? [Clarity, Spec §FR-008]
- [x] CHK017 - Are exclusion rules (technical failures only, counted and listed) stated? [Completeness, Spec §Edge Cases]
- [x] CHK018 - Is the run of record named as open with its predecessor and divergence note? [Dependency, Spec §US3, §FR-007]
- [x] CHK019 - Is the holdout exclusion stated? [Assumption, Spec §Edge Cases]
- [x] CHK020 - Is the named test with its anchored ctest line given? [Measurability, Spec §SC-004]
- [x] CHK021 - Are the evidence files of the run of record named (result.md and manifest under results/E-47)? [Completeness, Spec §US3]

## Notes

- Evaluated 2026-12-06. Fixed before ticking: CHK021 (US3 now names result.md, result.json, manifest.json,
  attempts.jsonl and deviations.md). 21/21 met.
