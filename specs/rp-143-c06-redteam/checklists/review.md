# Red-team Review Checklist: RP-143 C06

**Purpose**: Unit tests for the requirements of the C06 red-team literature review (blindness, preregistration, screening, verification, audit)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement quality satisfied; it does not mean the work is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [ ] CHK001 - Are the blind inputs enumerated precisely enough that reading any other C06 field is a detectable violation? [Completeness, Spec §Blind inputs, FR-001]
- [ ] CHK002 - Is a negation stated for every one of the four reasons and for the aesthetic clause, each with the kind of evidence that would establish it? [Completeness, Spec §Negations]
- [ ] CHK003 - Are at least 8 queries per reason preregistered, covering failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002]
- [ ] CHK004 - Are all Phase 2 audit inputs (C06.json, review-round2/3, argument node, counterarguments section) listed? [Completeness, FR-007]
- [ ] CHK005 - Are the required evidence fields (identity, sha256, locator, method, sample, numbers, quote, direct, music_domain) all specified? [Completeness, FR-005]

## Requirement Clarity

- [ ] CHK006 - Is "include" defined with objective criteria distinct from stance? [Clarity, Spec §Clarifications, FR-004]
- [ ] CHK007 - Is "direct" defined separately for revision/verifier mechanisms and music claims? [Clarity, Spec §Assumptions]
- [ ] CHK008 - Are the four verdict values defined with decision rules rather than labels only? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Is "top 15+ hits" tied to a defined ranking and page size per source given the 10-per-page cap? [Clarity, Spec §Clarifications]
- [ ] CHK010 - Is it clear whether stance is judged against the original or the revised reason text? [Clarity, Spec §Clarifications]
- [ ] CHK011 - Is "mixed" distinguished from "opposes" by a stated rule? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK012 - Do the base-rate counting rules (per reason plus "claim", unique works) agree between spec, data model and output contract? [Consistency, FR-006]
- [ ] CHK013 - Is the write-set in FR-009 consistent with the outputs listed in plan and contract? [Consistency, FR-009]

## Acceptance Criteria Quality

- [ ] CHK014 - Can SC-003 (>= 2 verified opposing/mixed entries per reason or explicit none) be checked from the output alone? [Measurability, SC-003]
- [ ] CHK015 - Is the quote-length limit stated as a measurable word count? [Measurability, SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Is handling defined for queries returning fewer than 15 hits, duplicates and works without OA full text? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is handling defined when Crossref and OpenAlex metadata disagree? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 - Are requirements defined for representativeness (surveys/replications weighted above single dramatic cases)? [Coverage, Spec §Clarifications]
- [ ] CHK019 - Is the treatment of targeted title lookups (outside preregistered queries) defined so they cannot inflate base rates? [Gap, research.md]

## Non-Functional (privacy, provenance, safety)

- [ ] CHK020 - Is it specified that the OpenAlex key is never logged, printed or put in a URL? [Security, FR-009]
- [ ] CHK021 - Are forbidden sources and actions (Semantic Scholar, paywall bypass, LLM/paid APIs, git writes, feature.json edits) explicit? [Security, FR-009, plan Constraints]

## Dependencies & Assumptions

- [ ] CHK022 - Is the dependency of RP-123 on this output (every finding answered) documented? [Dependency, contracts/redteam-output.md]
- [ ] CHK023 - Is the assumption that abstracts suffice for stance screening (but not for evidence) documented? [Assumption, research.md]

## Notes

- Generated autonomously with defaults: depth Standard, audience lead/reviewer. Items left unchecked (reviewer-owned).
