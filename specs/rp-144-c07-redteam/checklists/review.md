# Red-team Review Checklist: RP-144 C07

**Purpose**: Unit tests for the requirements of the C07 red-team literature review (blindness, preregistration, screening, verification, audit)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement quality satisfied; it does not mean the work is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 - Are the blind inputs enumerated precisely enough that reading any other C07 field (links, contrary, notes, argument node) is a detectable violation? [Completeness, Spec §Blind inputs, FR-001] (Met: Blind inputs and FR-001 (only claim_text, revised_claim, reason text/revised_text, scope.md))
- [x] CHK002 - Is a negation stated for every one of the four reasons, each with the kind of evidence that would establish it? [Completeness, Spec §Negations] (Met: Negations N1-N4 with the evidence that would establish each)
- [x] CHK003 - Are at least 8 queries per reason preregistered, covering failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002] (Met: Preregistered queries and FR-002 (8 per reason))
- [x] CHK004 - Are all Phase 2 audit inputs (C07.json, review-round2/3, argument node, counterarguments section) listed? [Completeness, FR-007] (Met: FR-007)
- [x] CHK005 - Are the required evidence fields (identity, sha256, locator, method, sample, numbers, quote, direct, music_domain) all specified? [Completeness, FR-005] (Met: FR-005 and data-model.md EvidenceEntry)

## Requirement Clarity

- [x] CHK006 - Is "include" defined with objective criteria distinct from stance? [Clarity, Spec §Clarifications, FR-004] (Met: Clarification 1 (include criteria) and FR-004)
- [x] CHK007 - Is "direct" defined for database/file-system/agent mechanism evidence versus music evidence? [Clarity, Spec §Clarifications] (Met: Clarification 5 and Assumptions)
- [x] CHK008 - Are the four verdict values defined with decision rules rather than labels only? [Clarity, Spec §Clarifications] (Met: Clarification 3 (decision rules))
- [x] CHK009 - Is "top hits" tied to a defined ranking and page size per source (OpenAlex 2x10, Crossref 15)? [Clarity, research.md] (Met: research.md (OpenAlex 2x10) and §Preregistered queries (Crossref 15); checklist-review Clarification adds DataCite top 20 for the 429 deviation)

## Requirement Consistency

- [x] CHK010 - Do the base-rate counting rules (per reason, unique works) agree between spec, data model and output contract? [Consistency, FR-006] (Met: FR-006, data-model.md base_rate and research.md (per reason, unique works))
- [x] CHK011 - Is the write-set in FR-009 consistent with the outputs listed in plan and contract? [Consistency, FR-009] (Met: FR-009, plan Constraints and contracts/redteam-output.md)
- [x] CHK012 - Is the R4 reason's own admission (a consequence of R1/R2) reflected in how its negation and verdict rule are framed? [Consistency, Spec §Negations] (Met: checklist-review Clarification: drop rule and independence check; N4 targets what R4 adds)

## Acceptance Criteria Quality

- [x] CHK013 - Can SC-003 (>= 2 verified opposing/mixed entries per reason or explicit none) be checked from the output alone? [Measurability, SC-003] (Met: checklist-review Clarification: SC-003 check from evidence bearing and cache_sha256)
- [x] CHK014 - Is the quote-length limit stated as a measurable word count? [Measurability, SC-005] (Met: SC-005 (fewer than 15 whitespace-separated tokens))

## Scenario and Edge Case Coverage

- [x] CHK015 - Is handling defined for queries returning fewer than 15 hits, duplicates and works without OA full text? [Edge Case, Spec §Edge Cases] (Met: Edge Cases (fewer than 15, duplicates, no OA full text))
- [x] CHK016 - Is handling defined when Crossref and OpenAlex metadata disagree? [Edge Case, Spec §Edge Cases] (Met: Edge Cases (record OpenAlex id and Crossref DOI, prefer version of record))
- [x] CHK017 - Are requirements defined for representativeness (multi-system studies weighted above single dramatic cases)? [Coverage, Spec §Clarifications] (Met: Clarification 4 (surveys and multi-system studies above single cases))

## Non-Functional (privacy, provenance, safety)

- [x] CHK018 - Is it specified that the OpenAlex key is never logged, printed or put in a URL? [Security, FR-009] (Met: FR-009 plus checklist-review Clarification (bearer header only, never printed, logged or in a URL; no keyless call on 429))
- [x] CHK019 - Are forbidden sources and actions (Semantic Scholar, paywall bypass, LLM/paid APIs, git writes) explicit? [Security, FR-009] (Met: FR-009 and plan Constraints)

## Dependencies & Assumptions

- [x] CHK020 - Is the dependency of RP-124 on this output (every finding answered) documented? [Dependency, contracts/redteam-output.md] (Met: contracts/redteam-output.md (RP-124 must answer every must_answer and audit finding))
- [x] CHK021 - Is the assumption that abstracts suffice for stance screening (but not for evidence) documented? [Assumption, research.md] (Met: research.md (stance from title and abstract; evidence needs the full-text locator))

## Notes

- Reviewed 2026-12-03 (checklist pass): all items met; spec/plan fixes noted inline.
- Generated autonomously with defaults: depth Standard, audience lead/reviewer.
