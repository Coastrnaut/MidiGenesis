# Red-team Review Checklist: RP-141 C04

**Purpose**: Unit tests for the requirements of the C04 red-team literature review (blindness, preregistration, screening, verification, audit)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement quality satisfied; it does not mean the work is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 - Are the blind inputs enumerated precisely enough that reading any other C04 field is a detectable violation? [Completeness, Spec §Blind inputs, FR-001] (Met: Blind inputs names the exact C04.json fields and scope.md; FR-001; delivered blind_note in redteam-C04.json)
- [x] CHK002 - Is a negation stated for every one of the four reasons, each with the kind of evidence that would establish it? [Completeness, Spec §Negations] (Met: Negations N1-N4, each with the evidence that would establish it)
- [x] CHK003 - Are at least 8 queries per reason preregistered, covering failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002] (Met: Preregistered queries R1-R4 and FR-002 (>= 8 per reason with the six query types); follow-ups labelled per checklist-review Clarification)
- [x] CHK004 - Are all Phase 2 audit inputs (C04.json, review-round2/3, argument node, counterarguments section) listed? [Completeness, FR-007] (Met: FR-007 lists C04.json, review-round2/3, argument node and counterarguments C04 section)
- [x] CHK005 - Are the required evidence fields (identity, sha256, locator, method, sample, numbers, quote, direct, music_domain) all specified? [Completeness, FR-005] (Met: FR-005 lists identity, sha256, locator, method/sample/result, quote, direct, music_domain)

## Requirement Clarity

- [x] CHK006 - Is "include" defined with objective criteria distinct from stance? [Clarity, Spec §Clarifications, FR-004a] (Met: FR-004a plus checklist-review Clarification: include = selected for verification, criteria separate from stance)
- [x] CHK007 - Is "direct" defined separately for agent-mechanism and music claims? [Clarity, Spec §Assumptions] (Met: Assumptions and FR-005: agent mechanisms tested in LLM agents; music claims on symbolic music)
- [x] CHK008 - Are the four verdict values defined with decision rules rather than labels only? [Clarity, Spec §Clarifications] (Met: Clarification Q3: decision rule for stands, narrow, concede, drop)
- [x] CHK009 - Is "top 15 hits" tied to a defined ranking per source? [Clarity, Spec §Assumptions] (Met: Assumptions plus checklist-review Clarification: OpenAlex relevance, Crossref score order)

## Requirement Consistency

- [x] CHK010 - Do the base-rate counting rules (per reason, unique works) agree between spec, data model and output contract? [Consistency, FR-006] (Met: FR-006, Assumptions, research.md and data-model.md base_rate all per reason over unique works, irrelevant in screened only)
- [x] CHK011 - Is the write-set in FR-009 consistent with the outputs listed in plan and contract? [Consistency, FR-009] (Met: FR-009 matches plan Outputs and Constraints and contracts/redteam-output.md (three lit files, docs/pdf, spec dir))

## Acceptance Criteria Quality

- [x] CHK012 - Can SC-003 (>= 2 verified opposing/mixed entries per reason or explicit none) be checked from the output alone? [Measurability, SC-003] (Met: checklist-review Clarification: count opposes/mixed evidence entries with pdf_path and cache_sha256)
- [x] CHK013 - Is the quote-length limit stated as a measurable word count? [Measurability, SC-005] (Met: FR-005 and SC-005: fewer than 15 whitespace-separated tokens (delivered max 14))

## Scenario and Edge Case Coverage

- [x] CHK014 - Is handling defined for queries returning fewer than 15 hits, duplicates and works without OA full text? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: fewer than 15 hits, no OA full text, duplicates)
- [x] CHK015 - Is handling defined when Crossref and OpenAlex metadata disagree? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: record OpenAlex id and Crossref DOI, prefer version of record)
- [x] CHK016 - Are requirements defined for representativeness (surveys/replications weighted above single dramatic cases)? [Coverage, Spec §Clarifications] (Met: Clarification Q4: surveys, replications, multi-benchmark, direct and budget-matched ranked higher)

## Non-Functional (privacy, provenance, safety)

- [x] CHK017 - Is it specified that the OpenAlex key is never logged, printed or put in a URL? [Security, FR-009] (Met: FR-009: bearer header only, never logged, printed, written or put in a URL)
- [x] CHK018 - Are forbidden sources and actions (Semantic Scholar, paywall bypass, LLM/paid APIs, git writes) explicit? [Security, FR-009] (Met: FR-009 and plan Constraints: no Semantic Scholar, paywall bypass, LLM/paid APIs or git writes)

## Dependencies & Assumptions

- [x] CHK019 - Is the dependency of RP-121 on this output (every finding answered) documented? [Dependency, contracts/redteam-output.md] (Met: contracts/redteam-output.md: RP-121 must answer every must_answer and audit finding)
- [x] CHK020 - Is the assumption that abstracts suffice for stance screening (but not for evidence) documented? [Assumption, research.md] (Met: research.md: stance from title and abstract; evidence requires the full-text locator read (FR-005))

## Notes

- Generated autonomously with defaults: depth Standard, audience lead/reviewer.
- Reviewed 2026-12-03 (checklist pass): all items met; spec/plan fixes noted inline.
