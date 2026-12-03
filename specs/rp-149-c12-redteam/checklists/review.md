# Red-team Rigor Checklist: RP-149 Red team C12

**Purpose**: Unit tests for the requirements of the C12 red-team review (blindness, preregistration, screening,
verification, representativeness, audit fairness)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the work is
done. `/speckit-implement` reads this state but does not change markers.

## Blindness

- [ ] CHK001 - Are the permitted blind inputs enumerated field by field, so that reading a link, note or contrary entry is unambiguously out of bounds? [Completeness, Spec §Blind inputs]
- [ ] CHK002 - Is the point at which Phase 2 may begin defined by an observable event (opposing case drafted)? [Clarity, Spec §FR-001]

## Preregistration

- [ ] CHK003 - Does each reason have >= 8 queries written before any search, including failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, §FR-002]
- [ ] CHK004 - Are neutral queries present that could return supporting evidence, so the base rate is not opposition-only by construction? [Coverage, Spec §FR-002]
- [ ] CHK005 - Is the handling of deviations from the preregistered list (added or dropped queries) specified? [Gap]

## Screening completeness

- [ ] CHK006 - Is the screening depth per query and per source quantified? [Clarity, Spec §Clarifications, §FR-004]
- [ ] CHK007 - Are stance categories defined relative to the reason text rather than the field of the work? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is deduplication across queries within a reason specified, and is its effect on base rates stated? [Consistency, Spec §Edge Cases, §Assumptions]

## Verification

- [ ] CHK009 - Are the identity, cache hash, locator, numbers and quote-length requirements for each evidence entry explicit? [Completeness, Spec §FR-005]
- [ ] CHK010 - Is the treatment of relevant works without open-access full text specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 - Is the directness convention for budget, retry and stop-reason mechanisms (home-field vs LLM) defined? [Clarity, Spec §Assumptions]

## Representativeness

- [ ] CHK012 - Does the spec require weighing surveys, multi-system studies and replications above single dramatic cases? [Coverage, Spec §Clarifications, research.md]
- [ ] CHK013 - Are base rates required for both sides per reason? [Completeness, Spec §FR-006]

## Audit fairness

- [ ] CHK014 - Are the audit dimensions (missed contrary, cherry-picking, overstated links, directness, base rate) each required per reason? [Completeness, Spec §FR-007]
- [ ] CHK015 - Are verdict values fixed and each tied to an obligation (scope for narrow, text for concede)? [Clarity, Spec §FR-007]
- [ ] CHK016 - Is it specified that the red team may conclude a reason stands when the opposition is answered by evidence? [Consistency, Spec §User Story 2]

## Constraints

- [ ] CHK017 - Is the write-set and the no-git/no-paid-API/no-key-logging constraint stated as a requirement? [Completeness, Spec §FR-009]

## Notes

- Items left unchecked for the reviewer; CHK005 is a known gap (deviations are to be logged in the JSON and spec if they occur).
