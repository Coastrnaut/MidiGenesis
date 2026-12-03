# Red-team Review Checklist: RP-144 C07

**Purpose**: Unit tests for the requirements of the C07 red-team literature review (blindness, preregistration, screening, verification, audit)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement quality satisfied; it does not mean the work is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [ ] CHK001 - Are the blind inputs enumerated precisely enough that reading any other C07 field (links, contrary, notes, argument node) is a detectable violation? [Completeness, Spec §Blind inputs, FR-001]
- [ ] CHK002 - Is a negation stated for every one of the four reasons, each with the kind of evidence that would establish it? [Completeness, Spec §Negations]
- [ ] CHK003 - Are at least 8 queries per reason preregistered, covering failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002]
- [ ] CHK004 - Are all Phase 2 audit inputs (C07.json, review-round2/3, argument node, counterarguments section) listed? [Completeness, FR-007]
- [ ] CHK005 - Are the required evidence fields (identity, sha256, locator, method, sample, numbers, quote, direct, music_domain) all specified? [Completeness, FR-005]

## Requirement Clarity

- [ ] CHK006 - Is "include" defined with objective criteria distinct from stance? [Clarity, Spec §Clarifications, FR-004]
- [ ] CHK007 - Is "direct" defined for database/file-system/agent mechanism evidence versus music evidence? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Are the four verdict values defined with decision rules rather than labels only? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Is "top hits" tied to a defined ranking and page size per source (OpenAlex 2x10, Crossref 15)? [Clarity, research.md]

## Requirement Consistency

- [ ] CHK010 - Do the base-rate counting rules (per reason, unique works) agree between spec, data model and output contract? [Consistency, FR-006]
- [ ] CHK011 - Is the write-set in FR-009 consistent with the outputs listed in plan and contract? [Consistency, FR-009]
- [ ] CHK012 - Is the R4 reason's own admission (a consequence of R1/R2) reflected in how its negation and verdict rule are framed? [Consistency, Spec §Negations]

## Acceptance Criteria Quality

- [ ] CHK013 - Can SC-003 (>= 2 verified opposing/mixed entries per reason or explicit none) be checked from the output alone? [Measurability, SC-003]
- [ ] CHK014 - Is the quote-length limit stated as a measurable word count? [Measurability, SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Is handling defined for queries returning fewer than 15 hits, duplicates and works without OA full text? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is handling defined when Crossref and OpenAlex metadata disagree? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Are requirements defined for representativeness (multi-system studies weighted above single dramatic cases)? [Coverage, Spec §Clarifications]

## Non-Functional (privacy, provenance, safety)

- [ ] CHK018 - Is it specified that the OpenAlex key is never logged, printed or put in a URL? [Security, FR-009]
- [ ] CHK019 - Are forbidden sources and actions (Semantic Scholar, paywall bypass, LLM/paid APIs, git writes) explicit? [Security, FR-009]

## Dependencies & Assumptions

- [ ] CHK020 - Is the dependency of RP-124 on this output (every finding answered) documented? [Dependency, contracts/redteam-output.md]
- [ ] CHK021 - Is the assumption that abstracts suffice for stance screening (but not for evidence) documented? [Assumption, research.md]

## Notes

- Generated autonomously with defaults: depth Standard, audience lead/reviewer.
