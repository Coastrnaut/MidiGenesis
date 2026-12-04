# Red-team Rigor Checklist: RP-149 Red team C12

**Purpose**: Unit tests for the requirements of the C12 red-team review (blindness, preregistration, screening,
verification, representativeness, audit fairness)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the work is
done. `/speckit-implement` reads this state but does not change markers.

## Blindness

- [x] CHK001 - Are the permitted blind inputs enumerated field by field, so that reading a link, note or contrary entry is unambiguously out of bounds? [Completeness, Spec §Blind inputs] (Met: Blind inputs section lists the fields; matches blind_inputs in redteam-C12.json)
- [x] CHK002 - Is the point at which Phase 2 may begin defined by an observable event (opposing case drafted)? [Clarity, Spec §FR-001] (Met: checklist-review Clarification defines the Phase 2 start event)

## Preregistration

- [x] CHK003 - Does each reason have >= 8 queries written before any search, including failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, §FR-002] (Met: 9 queries per reason; facet mapping and the null-result/replication limitation in Clarifications; FR-002 amended)
- [x] CHK004 - Are neutral queries present that could return supporting evidence, so the base rate is not opposition-only by construction? [Coverage, Spec §FR-002] (Met: neutral queries mapped in Clarifications; supports counted 34/26/9/19)
- [x] CHK005 - Is the handling of deviations from the preregistered list (added or dropped queries) specified? [Gap] (Met: new FR-010: deviations array plus supplementary-query logging)

## Screening completeness

- [x] CHK006 - Is the screening depth per query and per source quantified? [Clarity, Spec §Clarifications, §FR-004] (Met: Clarifications: planned depth plus as-run Crossref 15 + DataCite 15)
- [x] CHK007 - Are stance categories defined relative to the reason text rather than the field of the work? [Clarity, Spec §Clarifications] (Met: Clarification: stance against the reason text, not the field)
- [x] CHK008 - Is deduplication across queries within a reason specified, and is its effect on base rates stated? [Consistency, Spec §Edge Cases, §Assumptions] (Met: Edge Cases and Assumptions: once per reason; base rates count unique works)

## Verification

- [x] CHK009 - Are the identity, cache hash, locator, numbers and quote-length requirements for each evidence entry explicit? [Completeness, Spec §FR-005] (Met: FR-005 amended for openalex null under 429; sha256, locator, numbers, quote < 15 words)
- [x] CHK010 - Is the treatment of relevant works without open-access full text specified? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: screened but not verified, reported as unverified)
- [x] CHK011 - Is the directness convention for budget, retry and stop-reason mechanisms (home-field vs LLM) defined? [Clarity, Spec §Assumptions] (Met: Assumptions and Clarification: direct means tested in LLM agents or applications)

## Representativeness

- [x] CHK012 - Does the spec require weighing surveys, multi-system studies and replications above single dramatic cases? [Coverage, Spec §Clarifications, research.md] (Met: checklist-review Clarification on representativeness (research.md))
- [x] CHK013 - Are base rates required for both sides per reason? [Completeness, Spec §FR-006] (Met: FR-006: screened, opposes, supports, mixed per reason)

## Audit fairness

- [x] CHK014 - Are the audit dimensions (missed contrary, cherry-picking, overstated links, directness, base rate) each required per reason? [Completeness, Spec §FR-007] (Met: FR-007 lists the five audit dimensions per reason)
- [x] CHK015 - Are verdict values fixed and each tied to an obligation (scope for narrow, text for concede)? [Clarity, Spec §FR-007] (Met: checklist-review Clarification ties each verdict to an obligation)
- [x] CHK016 - Is it specified that the red team may conclude a reason stands when the opposition is answered by evidence? [Consistency, Spec §User Story 2] (Met: User Story 2 scenario 2 allows stands (R1 delivered stands))

## Constraints

- [x] CHK017 - Is the write-set and the no-git/no-paid-API/no-key-logging constraint stated as a requirement? [Completeness, Spec §FR-009] (Met: FR-009 write set, no git, no paid API, key never logged, no keyless fallback)

## Notes

- Reviewed 2026-12-03 (checklist pass before closing): every item evaluated against spec, plan, contracts and the delivered files; spec/plan fixed where needed (Clarifications marked "checklist review 2026-12-03").
