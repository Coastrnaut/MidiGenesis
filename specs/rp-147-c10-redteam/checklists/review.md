# Review Checklist: RP-147 Red team C10 (requirements quality)

**Purpose**: Unit tests for the red-team requirements: are blindness, preregistration, screening, verification, directness, base rate, audit, verdict and write-set requirements well specified?
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the work is done. `/speckit-implement` reads but does not change these markers.

## Requirement Completeness

- [x] CHK001 - Are the blind inputs enumerated field by field, so that reading anything else before Phase 2 is detectably out of scope? [Completeness, Spec §Blind inputs, FR-001] (Met: Section 'Blind inputs' lists the fields; FR-001)
- [x] CHK002 - Is a negation stated for every reason (R1..R4) and for the claim level, each with the kind of evidence that would establish it? [Completeness, Spec §Negations] (Met: Section 'Negations' N1-N4 and claim level, each with an Evidence line)
- [x] CHK003 - Does each reason have >= 8 preregistered queries that include failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002] (Met: 9 queries per reason; checklist-review Clarification records type coverage and the missing types as a preregistration limitation)
- [x] CHK004 - Are all evidence-entry fields required by the brief listed (identity, sha256, locator, method, finding with numbers, quote, direct, music_domain, bearing, limitations)? [Completeness, Spec §Key Entities, FR-005] (Met: Key Entities evidence entry and FR-005; delivered entries carry all fields)
- [x] CHK005 - Are the audit dimensions (missed contrary, cherry-picking, overstated, directness, base rate) required for every reason? [Completeness, Spec §US2] (Met: US2 and Key Entities reason audit (five dimensions); delivered audits have all five keys)

## Requirement Clarity

- [x] CHK006 - Is "include" defined with an objective rule (stance, OA full text, on-topic)? [Clarity, Spec §Clarifications] (Met: Clarification 1: stance, OA full text, on-topic; exclusion reasons listed)
- [x] CHK007 - Are the stance categories, including "mixed", defined against a fixed reason wording (original vs revised)? [Clarity, Spec §Clarifications] (Met: Clarification 2 (original wording) plus checklist-review stance definitions incl. mixed)
- [x] CHK008 - Are the four verdict values given decision rules rather than labels only? [Clarity, Spec §Clarifications] (Met: Clarification 3 gives a decision rule per verdict)
- [x] CHK009 - Is "direct" defined for privacy/provider mechanisms (tested in LLM agents or applications) as opposed to general web/app privacy measurements? [Clarity, Spec §Assumptions] (Met: Assumptions: direct = tested in LLM agents or applications)
- [x] CHK010 - Is "top 15 hits" made precise given the per-page cap of 10 (two pages)? [Clarity, Plan §Summary] (Met: Preregistered queries: pages 1-2 of 10 = 20 hits; Clarification on the Crossref/DataCite run)

## Requirement Consistency

- [x] CHK011 - Are the base-rate keys (R1..R4 plus claim) consistent between spec, data model and contract? [Consistency, Spec §Clarifications, data-model.md] (Met: Clarification 5, data-model RedteamC10.base_rate and delivered base_rate all R1..R4 plus claim)
- [x] CHK012 - Is the write-set identical in FR-008, the plan constraints and the quickstart? [Consistency] (Met: FR-008, plan Constraints and quickstart step 6 name the same set)
- [x] CHK013 - Is the ranking of evidence strength (surveys/large measurements over single cases) consistent with the brief's representativeness rule? [Consistency, Spec §Clarifications] (Met: Clarification 4 ranks surveys/large measurements/replications above single cases)

## Acceptance Criteria Quality

- [x] CHK014 - Are SC-001..SC-005 each objectively checkable from the three output files? [Measurability, Spec §Success Criteria] (Met: checklist-review Clarification maps SC-001..SC-005 to the spec and the three files)
- [x] CHK015 - Is the quote-length limit stated as a countable rule (< 15 words)? [Measurability, SC-005] (Met: SC-005 plus Clarification: word = whitespace token, under 15 (delivered max 14))

## Scenario and Edge Case Coverage

- [x] CHK016 - Is handling defined for queries with < 15 hits, duplicates within a reason, and missing OA full text? [Edge Case, Spec §Edge Cases] (Met: Edge Cases 1-3)
- [x] CHK017 - Is the case covered where the revised reason already concedes the opposing finding (conceded vs unanswered)? [Coverage, Spec §Clarifications] (Met: Clarification 2: conceded vs unanswered)
- [x] CHK018 - Is handling defined for arXiv works lacking a Crossref DOI? [Edge Case, Spec §Edge Cases] (Met: Edge Case 5: DataCite arXiv DOI)
- [x] CHK019 - Is it specified how works found outside the top-20 (targeted lookups) are logged? [Coverage, research.md] (Met: FR-003 now covers lookups; checklist-review Clarification names their source tags; research.md decision)

## Non-Functional (security, provenance)

- [x] CHK020 - Is the API-key handling requirement (header only, never printed/logged/stored) explicit? [Security, FR-009] (Met: FR-009)
- [x] CHK021 - Are prohibited sources and behaviours (Semantic Scholar, paywall bypass, LLM/paid APIs, executing downloads) stated? [Security, Plan §Constraints] (Met: plan Constraints: no Semantic Scholar, LLM/paid APIs, paywall bypass, executing downloads)
- [x] CHK022 - Is the no-git-writes and .specify/feature.json non-edit rule stated? [Constraint, FR-008, Plan §Constraints] (Met: FR-008 and plan Constraints)

## Dependencies & Assumptions

- [x] CHK023 - Is the dependency on RP-127 (the consumer that must answer findings) documented? [Dependency, contracts/redteam-output.md] (Met: contracts/redteam-output.md Consumers: RP-127)
- [x] CHK024 - Is the assumption that OpenAlex relevance ranking defines "top hits" recorded? [Assumption, Spec §Assumptions] (Met: Assumptions plus checklist-review Clarification for the 429 deviation)

## Notes

- Generated with Standard depth for the lead as reviewer; questions resolved autonomously from the brief.
