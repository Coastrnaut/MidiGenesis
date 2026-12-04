# Red-team Review Requirements Checklist: RP-157 Red team C20

**Purpose**: Unit tests for the requirements of the C20 red-team review (blinding, preregistration, logging, screening, verification, audit fairness, outputs)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the work is done. Defaults used (no interaction): depth Standard, audience Author/lead reviewer.

## Requirement Completeness

- [x] CHK001 - Are the blind inputs listed exhaustively, with the fields of lit/C20.json that may be read named? [Completeness, Spec §Blind inputs] (Met: Blind inputs section names the C20.json fields and scope.md; FR-001)
- [x] CHK002 - Is a negation stated for every reason (R1..R4) and for the claim level? [Completeness, Spec §Negations] (Met: Negations N1-N4 and claim level)
- [x] CHK003 - Are at least 8 queries preregistered for each reason, including failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §FR-002] (Met: 9 queries per reason; new Clarification maps the six query types per reason)
- [x] CHK004 - Are all fields of a search-log line and a screening row defined? [Completeness, Spec §Key Entities] (Met: Key Entities and data-model.md define both; delivered CSV/JSONL headers match)
- [x] CHK005 - Are all evidence-entry fields required by the brief (identity, sha256, locator, method, finding, quote, direct, music_domain, bearing, limitations) specified? [Completeness, Spec §FR-005] (Met: FR-005 now lists identity, sha256, locator, method, finding, quote, direct, music_domain, bearing, limitations)
- [x] CHK006 - Are the Phase 2 audit inputs (lit/C20.json, review files, argument node, counterarguments section) all named? [Completeness, Spec §FR-007] (Met: FR-007 now names lit/C20.json, review files, argument node and counterarguments C20 section)

## Requirement Clarity

- [x] CHK007 - Is "direct" defined for a research-method claim like C20, distinct from the music and agent conventions? [Clarity, Spec §Assumptions] (Met: Assumptions: direct = mechanism measured on computational research artifacts; music_domain separate)
- [x] CHK008 - Are include/exclude criteria and allowed exclusion reasons stated? [Clarity, Spec §Clarifications] (Met: Clarification 1 gives include criteria and the allowed exclusion reasons (amended to the delivered one))
- [x] CHK009 - Are the verdict categories (stands/narrow/concede/drop) defined with decision rules? [Clarity, Spec §Clarifications] (Met: Clarification 3 gives decision rules for stands, narrow, concede, drop)
- [x] CHK010 - Is "top hits" defined given the switch from OpenAlex to Crossref/DataCite? [Clarity, Spec §Clarifications] (Met: Clarification 5 and Assumptions: Crossref top 20 plus DataCite arXiv top 10, deduplicated)
- [x] CHK011 - Is the wording against which stance is judged (original vs revised reason text) specified? [Clarity, Spec §FR-010] (Met: Clarification 2 and FR-010: original text; audit marks conceded vs unanswered against the revised text)

## Requirement Consistency

- [x] CHK012 - Is the source list consistent between the spec, plan and research decisions (Crossref, DataCite, Europe PMC, OpenAlex ID lookups only)? [Consistency, Spec §Preregistered queries] (Met: Sources paragraph, plan Primary Dependencies and research.md all name Crossref, DataCite arXiv, optional Europe PMC, OpenAlex ID lookups only)
- [x] CHK013 - Are the query counts in SC-001 consistent with the preregistered lists (9 per reason, 8 claim-level)? [Consistency, Spec §SC-001] (Met: 9 per reason x 4 = 36 plus 8 claim-level, matching SC-001)
- [x] CHK014 - Is the downstream consumer feature (RP-137) named consistently across spec and contract? [Consistency] (Met: User Story 1 and contracts/redteam-output.md both name RP-137)

## Acceptance Criteria Quality

- [x] CHK015 - Can ">= 15 hits screened per query" be checked from the log alone (summing sources per query)? [Measurability, Spec §SC-002] (Met: SC-002 now defines the check by summing screened per reason and query across sources)
- [x] CHK016 - Is the quote-length limit (<15 words) measurable by a stated rule? [Measurability, Spec §SC-005] (Met: SC-005 now counts whitespace-separated tokens)
- [x] CHK017 - Is the base-rate computation (unique works per reason, irrelevant excluded from stance counts) specified? [Measurability, Spec §Assumptions] (Met: Assumptions: each work once per reason; irrelevant counted in screened only, not in stance counts)

## Scenario and Edge Case Coverage

- [x] CHK018 - Is behaviour defined when a query returns fewer than 15 hits? [Edge Case, Spec §Edge Cases] (Met: Edge Case: screen all and log the count)
- [x] CHK019 - Is behaviour defined when an included work has no open-access full text? [Edge Case, Spec §Edge Cases] (Met: Edge Case: screened, not verified evidence, reported as a lead)
- [x] CHK020 - Is behaviour defined when OpenAlex ID lookups also return 429? [Edge Case, Spec §Edge Cases] (Met: Edge Case: openalex null with reason; identity on Crossref/DataCite)
- [x] CHK021 - Is behaviour defined when lit/C20.json changes during the audit (concurrent Phase B agent)? [Edge Case, Spec §Edge Cases] (Met: Edge Case: audit the state read at a recorded time and note it)
- [x] CHK022 - Is it specified how representativeness is weighed (surveys/replications over single cases)? [Coverage, Spec §Clarifications] (Met: Clarification 4 ranks surveys, meta-analyses and replications above single cases)

## Non-Functional (integrity, privacy, provenance)

- [x] CHK023 - Are key-handling constraints (bearer header only, never logged, no keyless evasion, no funds) stated? [Security, Spec §FR-009] (Met: FR-009: bearer header only, never printed/logged/stored, no keyless calls, no funds)
- [x] CHK024 - Is the write-set limited and the read-only status of lit/C20.json, argument nodes and the ledger stated? [Spec §FR-008] (Met: FR-008: write-set limited; lit/C20.json, nodes and ledger read-only)
- [x] CHK025 - Is the treatment of downloaded PDFs as untrusted data stated? [Gap] (Met: FR-008: downloaded PDFs untrusted, never executed, text-extracted by scripts outside docs/pdf)

## Dependencies & Assumptions

- [x] CHK026 - Is the OpenAlex outage deviation and its effect on ranking quality required to be recorded? [Assumption, Spec §Preregistered queries] (Met: New Clarification requires search_deviation with the outage and its ranking effect; delivered in redteam-C20.json)
- [x] CHK027 - Is the assumption that the revised claim already concedes LLM nondeterminism recorded so the audit can mark findings as conceded vs unanswered? [Assumption, Spec §Blind inputs] (Met: Blind inputs paragraph records the concession; Clarification 2 marks conceded vs unanswered)

## Notes

- `/speckit-implement` reads this checklist but does not change markers.
