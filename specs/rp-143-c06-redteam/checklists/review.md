# Red-team Review Checklist: RP-143 C06

**Purpose**: Unit tests for the requirements of the C06 red-team literature review (blindness, preregistration, screening, verification, audit)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement quality satisfied; it does not mean the work is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 - Are the blind inputs enumerated precisely enough that reading any other C06 field is a detectable violation? [Completeness, Spec §Blind inputs, FR-001] (Met: Spec Blind inputs lists the C06.json fields claim_text, revised_claim and each reason's text/revised_text plus scope.md; FR-001)
- [x] CHK002 - Is a negation stated for every one of the four reasons and for the aesthetic clause, each with the kind of evidence that would establish it? [Completeness, Spec §Negations] (Met: Spec Negations N1-N4 and the aesthetic clause, each with an Evidence line)
- [x] CHK003 - Are at least 8 queries per reason preregistered, covering failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002] (Met: Spec Preregistered queries: 9 per reason R1-R4 and 8 claim-level, covering failure, null, replication, limitation, survey and neutral terms; FR-002)
- [x] CHK004 - Are all Phase 2 audit inputs (C06.json, review-round2/3, argument node, counterarguments section) listed? [Completeness, FR-007] (Met: FR-007 lists C06.json in full, review-round2-*.json, review-round3-C06.json, argument-nodes/C06.md and counterarguments.md C06)
- [x] CHK005 - Are the required evidence fields (identity, sha256, locator, method, sample, numbers, quote, direct, music_domain) all specified? [Completeness, FR-005] (Met: FR-005 plus checklist-review Clarification naming the entry fields (identity, pdf_path, cache_sha256, locator, method with sample, finding with numbers, quote, direct, music_domain))

## Requirement Clarity

- [x] CHK006 - Is "include" defined with objective criteria distinct from stance? [Clarity, Spec §Clarifications, FR-004] (Met: Clarifications: include = on-topic, stance-relevant, open-access full text readable; every exclude has a reason (FR-004))
- [x] CHK007 - Is "direct" defined separately for revision/verifier mechanisms and music claims? [Clarity, Spec §Assumptions] (Met: Assumptions: mechanisms direct = tested in LLM agents or applications; music claims direct = measured on symbolic music or music generation)
- [x] CHK008 - Are the four verdict values defined with decision rules rather than labels only? [Clarity, Spec §Clarifications] (Met: Clarifications: stands/narrow/concede/drop each with a decision rule)
- [x] CHK009 - Is "top 15+ hits" tied to a defined ranking and page size per source given the 10-per-page cap? [Clarity, Spec §Clarifications] (Met: Clarifications: two OpenAlex pages of 10 (20 hits) ranked by OpenAlex relevance (Assumptions), Crossref rows 15)
- [x] CHK010 - Is it clear whether stance is judged against the original or the revised reason text? [Clarity, Spec §Clarifications] (Met: Clarifications: stance against the original reason text; audit reports conceded vs unanswered for the revised text)
- [x] CHK011 - Is "mixed" distinguished from "opposes" by a stated rule? [Clarity, Spec §Clarifications] (Met: Clarifications: mixed = gain and loss/null; opposes = main result null or negative)

## Requirement Consistency

- [x] CHK012 - Do the base-rate counting rules (per reason plus "claim", unique works) agree between spec, data model and output contract? [Consistency, FR-006] (Met: FR-006, Assumptions and data-model.md agree: base_rate R1..R4 plus claim, each work once per reason, irrelevant in screened only)
- [x] CHK013 - Is the write-set in FR-009 consistent with the outputs listed in plan and contract? [Consistency, FR-009] (Met: FR-009 and plan Constraints agree: spec dir, three redteam lit files, new PDFs in docs/pdf)

## Acceptance Criteria Quality

- [x] CHK014 - Can SC-003 (>= 2 verified opposing/mixed entries per reason or explicit none) be checked from the output alone? [Measurability, SC-003] (Met: SC-003 checked from redteam-C06.json reasons[].evidence (cache_sha256, bearing) alone)
- [x] CHK015 - Is the quote-length limit stated as a measurable word count? [Measurability, SC-005] (Met: SC-005 and FR-005: fewer than 15 whitespace-separated tokens)

## Scenario and Edge Case Coverage

- [x] CHK016 - Is handling defined for queries returning fewer than 15 hits, duplicates and works without OA full text? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: fewer than 15 hits, duplicates once per reason, no OA full text listed as unverified)
- [x] CHK017 - Is handling defined when Crossref and OpenAlex metadata disagree? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: record OpenAlex id and Crossref DOI, prefer the version of record)
- [x] CHK018 - Are requirements defined for representativeness (surveys/replications weighted above single dramatic cases)? [Coverage, Spec §Clarifications] (Met: Clarifications: surveys, meta-analyses, multi-benchmark and replication studies ranked above single benchmarks)
- [x] CHK019 - Is the treatment of targeted title lookups (outside preregistered queries) defined so they cannot inflate base rates? [Gap, research.md] (Met: checklist-review Clarification: openalex-title lookups logged and labelled, at most one screened work each (4 of 1,011), no verdict rests on them)

## Non-Functional (privacy, provenance, safety)

- [x] CHK020 - Is it specified that the OpenAlex key is never logged, printed or put in a URL? [Security, FR-009] (Met: FR-009 (amended) and checklist-review Clarification: bearer header only, never logged, printed, written or put in a URL)
- [x] CHK021 - Are forbidden sources and actions (Semantic Scholar, paywall bypass, LLM/paid APIs, git writes, feature.json edits) explicit? [Security, FR-009, plan Constraints] (Met: FR-009 (amended) and plan Constraints: no Semantic Scholar, paywall bypass, LLM/paid APIs, git writes or feature.json edits; no keyless OpenAlex on 429)

## Dependencies & Assumptions

- [x] CHK022 - Is the dependency of RP-123 on this output (every finding answered) documented? [Dependency, contracts/redteam-output.md] (Met: contracts/redteam-output.md Consumers line plus checklist-review Clarification (C06.json redteam_response, node strongest counterargument))
- [x] CHK023 - Is the assumption that abstracts suffice for stance screening (but not for evidence) documented? [Assumption, research.md] (Met: research.md decision 1 plus checklist-review Clarification: abstracts for stance screening only, full text for evidence)

## Notes

- Reviewed 2026-12-03 (checklist pass): all items met; spec/plan fixes noted inline.
