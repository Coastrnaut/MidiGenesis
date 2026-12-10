# Review Checklist: Q9 reference provenance, bounded domain and fallback (RP-197)

**Purpose**: Unit tests for the requirements text of RP-197 (rule completeness, expected-value determinacy, fallback,
provenance, outcome-blindness) before tasks and implement.
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirements-quality item met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are all four Q9 parts (9a, 9b, 9c, 9d) required to be stated in the rule file with their numbers? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the fields of a reference entry and the expected row count required? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the bounded domain defined for finite, wide-integer, real and seed parameters? [Completeness, Spec §FR-003, research D3]
- [x] CHK004 - Is the census receipt check defined with its failure condition? [Completeness, Spec §FR-004]
- [x] CHK005 - Are all case sources (b85r6, R7, r19-07, b108) named for the case list? [Completeness, Spec §FR-005]
- [x] CHK006 - Are the 12 branches that need a pass and a fail case listed by name? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK007 - Is "independent of GEN" defined by an observable test (producer, handler digest, replay match)? [Clarity, Spec §FR-002, data-model]
- [x] CHK008 - Is the direction of allowed threshold moves stated? [Clarity, Spec §FR-007, Clarifications]
- [x] CHK009 - Is "frozen by hash" defined (algorithm, bytes, where recorded)? [Clarity, Spec §FR-009, Clarifications]
- [x] CHK010 - Is the fallback text quoted exactly, including the results wording? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK011 - Do the thresholds in the spec (k_e 16, k_n 24, coverage 50% over runs >= 8) match b98 §1.5 and design v6.5 §8? [Consistency, Spec §FR-001]
- [x] CHK012 - Is the per-track 9c rule consistent between Edge Cases and Clarifications (split copies)? [Consistency]
- [x] CHK013 - Are departures from b98 required to be listed, so the rule and its source do not silently conflict? [Consistency, Spec §FR-001, research D2]

## Acceptance Criteria Quality

- [x] CHK014 - Can SC-002 (no case needing an unstated judgement) be checked by an independent reader? [Measurability, Spec §SC-002]
- [x] CHK015 - Are the receipts owed by others (Q9R PASS, census) stated as blocked rather than as met? [Acceptance Criteria, Spec §SC-005, §SC-006]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are short tracks, drums, 49/50% coverage, aliased ids and trivial injected blocks covered? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the case where neither Q9R PASS nor owner words exist by registration defined? [Exception Flow, Spec §FR-008]
- [x] CHK018 - Are expected values required under both the primary rule and the fallback? [Coverage, Spec §FR-005]

## Non-Functional, Dependencies and Assumptions

- [x] CHK019 - Are outcome-blindness, zero spend, no product change and no frozen-file edits required? [Non-Functional, Spec §FR-011]
- [x] CHK020 - Is the Q9R independence (non-writer, blind to arm outcomes, recomputes values) required? [Dependency, Spec §FR-007, Clarifications]
- [x] CHK021 - Is the dependency on MG-1145 stated with what stays blocked until it lands? [Dependency, Spec §SC-006, Input]
- [x] CHK022 - Is the wording ban (no originality or copyright claim) stated? [Non-Functional, Spec §FR-010]

## Notes

- Evaluated by the writer after generation at the reviewer's (research lead's) request; unmet items are fixed in the
  spec or plan before ticking.
