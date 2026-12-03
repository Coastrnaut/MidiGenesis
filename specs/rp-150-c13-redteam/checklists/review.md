# Red-team Review Requirements Checklist: RP-150 Red team C13

**Purpose**: Unit tests for the requirements of the C13 red-team review (blindness, preregistration, screening, verification, audit, output)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the work is done. `/speckit-implement` reads this state but does not change markers.

Defaults (no interaction): depth Standard; audience Author/lead; focus clusters: evidence integrity and audit fairness.

## Requirement Completeness

- [x] CHK001 - Are the blind inputs enumerated field by field so that reading anything else before Phase 2 is detectable? [Completeness, Spec §Blind inputs, FR-001] (Met: Blind inputs section names C13.json claim_text, revised_claim and each reason's text/revised_text plus scope.md; FR-001)
- [x] CHK002 - Is a negation stated for every reason and for the claim level, including both attack sides (better than / worse than diagnostic)? [Completeness, Spec §Negations] (Met: Negations section: N1-N4 and claim level, each with sides (a) and (b))
- [x] CHK003 - Are at least 8 queries per reason listed with failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002] (Met: Preregistered queries: 9 per reason; checklist-review Clarification maps the query types across reasons; FR-002 aligned)
- [x] CHK004 - Are all Phase 2 audit inputs (C13.json, review-round2-*, review-round3-C13, argument node, counterarguments section) named? [Completeness, FR-007] (Met: FR-007 names lit/C13.json, review-round2-*.json, review-round3-C13.json, argument-nodes/C13.md and counterarguments.md C13)
- [x] CHK005 - Are all brief-schema fields of an evidence entry required, including limitations and bearing? [Completeness, FR-005, data-model.md] (Met: FR-005 and Key Entities (evidence entry incl. bearing, limitations), data-model.md; delivered entries carry all fields)

## Requirement Clarity

- [x] CHK006 - Is "direct" defined separately for music-measurement reasons and for the optimisation reason R3? [Clarity, research.md, FR-005] (Met: checklist-review Clarification: direct for R1, R2, R4 vs R3 (optimisation in a music generator); FR-005 aligned with delivered labels)
- [x] CHK007 - Is the stance rule for side-(b) works (metric invalid for its own construct) unambiguous? [Clarity, Spec §Clarifications] (Met: Clarifications (stance against the reason text for side (b)) and Edge Cases)
- [x] CHK008 - Is "top hits" defined (OpenAlex relevance order, 2 pages of 10; Crossref 15)? [Clarity, Spec §Clarifications] (Met: Clarifications (top 20 OpenAlex, Crossref 15), Source deviation and Assumptions (Crossref rows 20 and DataCite relevance order when OpenAlex is 429))
- [x] CHK009 - Are the verdict categories stands/narrow/concede/drop defined with what each must supply (scope, conceded text)? [Clarity, FR-007] (Met: checklist-review Clarification defines stands, narrow, concede, drop and what each supplies)

## Requirement Consistency

- [x] CHK010 - Do base-rate counts in the JSON have to equal the CSV stance counts per reason? [Consistency, contracts/redteam-output.md] (Met: contracts/redteam-output.md item 1 requires base_rate to match the CSV (delivered: R1 269/7/12/10 etc. match))
- [x] CHK011 - Is the write-set identical across spec FR-009, plan constraints and quickstart step 5? [Consistency] (Met: FR-009, plan.md Constraints and quickstart.md step 5 name the same set: spec dir, three redteam lit files, new PDFs in docs/pdf)

## Acceptance Criteria Quality

- [x] CHK012 - Is SC-003 (>= 2 verified opposing/mixed works per reason, or explicit none-found) objectively checkable? [Measurability, SC-003] (Met: checklist-review Clarification: count opposes/mixed evidence entries with cache_sha256, pdf_path, locator, else audit states none found)
- [x] CHK013 - Is the quote-length limit (< 15 words) stated as a checkable rule for all three outputs? [Measurability, SC-005] (Met: checklist-review Clarification: every quote field under 15 whitespace tokens; JSONL and CSV hold no quotes; SC-005)

## Scenario & Edge Case Coverage

- [x] CHK014 - Is handling defined for queries returning fewer than 15 hits and for duplicate hits within a reason? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: fewer than 15 hits screened in full and logged; duplicates recorded once per reason)
- [x] CHK015 - Is handling defined for included works lacking an open-access PDF? [Edge Case, Spec §Edge Cases] (Met: Edge Cases and Clarifications: no OA PDF -> screened, not verified evidence, reported as unverified)
- [x] CHK016 - Is the case where the revised claim already concedes a point (named narrow agreement) addressed in how the audit treats it? [Coverage, Gap] (Met: checklist-review Clarification: support only for an already-conceded point is mixed and reported as already answered unless it widens the concession)

## Non-Functional (integrity, privacy, provenance)

- [x] CHK017 - Are key-handling (bearer header only, never logged) and forbidden sources (Semantic Scholar, paywall bypass, LLM APIs) stated? [Security, FR-009] (Met: FR-009, Assumptions and Source deviation (bearer header only, no keyless workaround; no Semantic Scholar, paywall bypass or LLM APIs))
- [x] CHK018 - Is representativeness (surveys/meta-analyses weigh more than single cases) required in building the opposing argument? [Assumption, Gap] (Met: checklist-review Clarification: surveys and multi-system studies weigh more; base rate reported beside each opposing argument)

## Notes

- Reviewed 2026-12-03 (checklist pass): all items met; spec/plan fixes noted inline.
