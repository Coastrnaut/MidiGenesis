# Red-team Review Requirements Checklist: RP-156 Red team C19

**Purpose**: Unit tests for the requirements of the C19 red-team review (blindness, preregistration, screening,
verification, audit fairness)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the work
is done. `/speckit-implement` reads these markers but does not change them.

## Blindness

- [ ] CHK001 - Are the blind inputs enumerated exactly, field by field, so that any other read of C19 material before
  Phase 2 is identifiable as a breach? [Completeness, Spec §Blind inputs, FR-001]
- [ ] CHK002 - Is the point at which Phase 2 may begin defined (opposing case drafted per reason) rather than left to
  judgement? [Clarity, Spec §FR-001]
- [ ] CHK003 - Does the spec say how a breach of blindness would be recorded if it happened? [Gap]

## Preregistration

- [ ] CHK004 - Are at least 8 queries per reason fixed in the spec before any search, with failure, null-result,
  limitation, survey and neutral terms represented for each reason? [Completeness, Spec §Preregistered queries, FR-002]
- [ ] CHK005 - Is the handling of post hoc (supplementary) queries defined so they cannot inflate the base rate?
  [Consistency, Spec §Clarifications, research D5]
- [ ] CHK006 - Is the source deviation (OpenAlex unavailable, Crossref + DataCite used) documented with its effect on
  comparability? [Clarity, Spec §Preregistered queries, research D1]

## Screening

- [ ] CHK007 - Is "top hits" defined per source with numbers (Crossref 20, DataCite 15)? [Measurability, Spec §Clarifications]
- [ ] CHK008 - Are stance categories defined operationally for each reason, including what "opposes" means for
  near-truism reasons such as R2? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Is duplicate handling within and across reasons specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Is every exclusion required to carry a reason? [Completeness, Spec §FR-004]

## Verification

- [ ] CHK011 - Are the identity, cache hash, locator, numbers and quote-length requirements stated for every included
  work? [Completeness, Spec §FR-005]
- [ ] CHK012 - Is the directness convention specified separately for music reasons (R2, R4) and
  provenance/licensing reasons (R1, R3)? [Consistency, Spec §Clarifications, FR-005]
- [ ] CHK013 - Is the treatment of works without open-access full text specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is representativeness (surveys, replications weigh more than single cases) part of the stated
  requirements? [Gap]

## Audit fairness

- [ ] CHK015 - Are the audit fields per reason (missed contrary, cherry-picking, overstated, directness, base rate)
  each required? [Completeness, Spec §FR-007]
- [ ] CHK016 - Is the verdict vocabulary fixed and is proposed wording required for every reason? [Measurability, Spec §SC-004]
- [ ] CHK017 - Is the requirement that base-rate counts in the JSON equal the CSV counts stated? [Consistency, contracts]
- [ ] CHK018 - Are the files Phase 2 must read listed, including the review files covering C19? [Completeness, Spec §FR-007]
- [ ] CHK019 - Is the write-set restricted and are forbidden actions (git writes, unkeyed OpenAlex, funds, Semantic
  Scholar, arXiv API) explicit? [Completeness, Spec §FR-009]

## Notes

- Items are for the reviewer; the agent does not tick them.
