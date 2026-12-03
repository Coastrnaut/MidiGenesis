# Review Checklist: RP-147 Red team C10 (requirements quality)

**Purpose**: Unit tests for the red-team requirements: are blindness, preregistration, screening, verification, directness, base rate, audit, verdict and write-set requirements well specified?
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the work is done. `/speckit-implement` reads but does not change these markers.

## Requirement Completeness

- [ ] CHK001 - Are the blind inputs enumerated field by field, so that reading anything else before Phase 2 is detectably out of scope? [Completeness, Spec §Blind inputs, FR-001]
- [ ] CHK002 - Is a negation stated for every reason (R1..R4) and for the claim level, each with the kind of evidence that would establish it? [Completeness, Spec §Negations]
- [ ] CHK003 - Does each reason have >= 8 preregistered queries that include failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002]
- [ ] CHK004 - Are all evidence-entry fields required by the brief listed (identity, sha256, locator, method, finding with numbers, quote, direct, music_domain, bearing, limitations)? [Completeness, Spec §Key Entities, FR-005]
- [ ] CHK005 - Are the audit dimensions (missed contrary, cherry-picking, overstated, directness, base rate) required for every reason? [Completeness, Spec §US2]

## Requirement Clarity

- [ ] CHK006 - Is "include" defined with an objective rule (stance, OA full text, on-topic)? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Are the stance categories, including "mixed", defined against a fixed reason wording (original vs revised)? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Are the four verdict values given decision rules rather than labels only? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Is "direct" defined for privacy/provider mechanisms (tested in LLM agents or applications) as opposed to general web/app privacy measurements? [Clarity, Spec §Assumptions]
- [ ] CHK010 - Is "top 15 hits" made precise given the per-page cap of 10 (two pages)? [Clarity, Plan §Summary]

## Requirement Consistency

- [ ] CHK011 - Are the base-rate keys (R1..R4 plus claim) consistent between spec, data model and contract? [Consistency, Spec §Clarifications, data-model.md]
- [ ] CHK012 - Is the write-set identical in FR-008, the plan constraints and the quickstart? [Consistency]
- [ ] CHK013 - Is the ranking of evidence strength (surveys/large measurements over single cases) consistent with the brief's representativeness rule? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK014 - Are SC-001..SC-005 each objectively checkable from the three output files? [Measurability, Spec §Success Criteria]
- [ ] CHK015 - Is the quote-length limit stated as a countable rule (< 15 words)? [Measurability, SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Is handling defined for queries with < 15 hits, duplicates within a reason, and missing OA full text? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is the case covered where the revised reason already concedes the opposing finding (conceded vs unanswered)? [Coverage, Spec §Clarifications]
- [ ] CHK018 - Is handling defined for arXiv works lacking a Crossref DOI? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 - Is it specified how works found outside the top-20 (targeted lookups) are logged? [Coverage, research.md]

## Non-Functional (security, provenance)

- [ ] CHK020 - Is the API-key handling requirement (header only, never printed/logged/stored) explicit? [Security, FR-009]
- [ ] CHK021 - Are prohibited sources and behaviours (Semantic Scholar, paywall bypass, LLM/paid APIs, executing downloads) stated? [Security, Plan §Constraints]
- [ ] CHK022 - Is the no-git-writes and .specify/feature.json non-edit rule stated? [Constraint, FR-008, Plan §Constraints]

## Dependencies & Assumptions

- [ ] CHK023 - Is the dependency on RP-127 (the consumer that must answer findings) documented? [Dependency, contracts/redteam-output.md]
- [ ] CHK024 - Is the assumption that OpenAlex relevance ranking defines "top hits" recorded? [Assumption, Spec §Assumptions]

## Notes

- Generated with Standard depth for the lead as reviewer; questions resolved autonomously from the brief.
