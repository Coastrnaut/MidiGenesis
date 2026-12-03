# Red-team Review Requirements Checklist: RP-156 Red team C19

**Purpose**: Unit tests for the requirements of the C19 red-team review (blindness, preregistration, screening,
verification, audit fairness)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the work
is done. `/speckit-implement` reads these markers but does not change them.

## Blindness

- [x] CHK001 - Are the blind inputs enumerated exactly, field by field, so that any other read of C19 material before
  Phase 2 is identifiable as a breach? [Completeness, Spec §Blind inputs, FR-001] (Met: Blind inputs section and delivered blind_inputs field match)
- [x] CHK002 - Is the point at which Phase 2 may begin defined (opposing case drafted per reason) rather than left to
  judgement? [Clarity, Spec §FR-001] (Met: checklist-review Clarification: negation and opposing_argument drafted for all four reasons)
- [x] CHK003 - Does the spec say how a breach of blindness would be recorded if it happened? [Gap] (Met: checklist-review Clarification: recorded in blind_inputs and the hand-off; none occurred)

## Preregistration

- [x] CHK004 - Are at least 8 queries per reason fixed in the spec before any search, with failure, null-result,
  limitation, survey and neutral terms represented for each reason? [Completeness, Spec §Preregistered queries, FR-002] (Met: 9 queries per reason fixed before search; type coverage and the null-result/replication gap recorded as a preregistration limitation)
- [x] CHK005 - Is the handling of post hoc (supplementary) queries defined so they cannot inflate the base rate?
  [Consistency, Spec §Clarifications, research D5] (Met: checklist-review Clarification: flagged rows, of_which_supplementary_post_hoc, preregistered count derivable)
- [x] CHK006 - Is the source deviation (OpenAlex unavailable, Crossref + DataCite used) documented with its effect on
  comparability? [Clarity, Spec §Preregistered queries, research D1] (Met: Preregistered queries section and comparability Clarification (Crossref floor))

## Screening

- [x] CHK007 - Is "top hits" defined per source with numbers (Crossref 20, DataCite 15)? [Measurability, Spec §Clarifications] (Met: Clarification: Crossref 20, DataCite 15)
- [x] CHK008 - Are stance categories defined operationally for each reason, including what "opposes" means for
  near-truism reasons such as R2? [Clarity, Spec §Clarifications] (Met: Clarification on opposes/mixed/supports plus negations N1-N4 per reason)
- [x] CHK009 - Is duplicate handling within and across reasons specified? [Edge Case, Spec §Edge Cases] (Met: Clarification and Edge Cases: once per reason, may recur across reasons)
- [x] CHK010 - Is every exclusion required to carry a reason? [Completeness, Spec §FR-004] (Met: FR-004)

## Verification

- [x] CHK011 - Are the identity, cache hash, locator, numbers and quote-length requirements stated for every included
  work? [Completeness, Spec §FR-005] (Met: FR-005)
- [x] CHK012 - Is the directness convention specified separately for music reasons (R2, R4) and
  provenance/licensing reasons (R1, R3)? [Consistency, Spec §Clarifications, FR-005] (Met: Clarification and FR-005)
- [x] CHK013 - Is the treatment of works without open-access full text specified? [Edge Case, Spec §Edge Cases] (Met: Edge Case: listed in screening, not verified evidence)
- [x] CHK014 - Is representativeness (surveys, replications weigh more than single cases) part of the stated
  requirements? [Gap] (Met: FR-010 (added); delivered base_rate_comment weighs audits vs frameworks)

## Audit fairness

- [x] CHK015 - Are the audit fields per reason (missed contrary, cherry-picking, overstated, directness, base rate)
  each required? [Completeness, Spec §FR-007] (Met: FR-007 now names the five audit fields)
- [x] CHK016 - Is the verdict vocabulary fixed and is proposed wording required for every reason? [Measurability, Spec §SC-004] (Met: US2 fixed set, verdict definitions Clarification, SC-004)
- [x] CHK017 - Is the requirement that base-rate counts in the JSON equal the CSV counts stated? [Consistency, contracts] (Met: FR-006 now requires equality with the CSV, matching contract item 3; checked 721 rows)
- [x] CHK018 - Are the files Phase 2 must read listed, including the review files covering C19? [Completeness, Spec §FR-007] (Met: FR-007)
- [x] CHK019 - Is the write-set restricted and are forbidden actions (git writes, unkeyed OpenAlex, funds, Semantic
  Scholar, arXiv API) explicit? [Completeness, Spec §FR-009] (Met: FR-009 (now adds keyless OpenAlex and funds))

## Notes

- Items are for the reviewer; the agent does not tick them.
