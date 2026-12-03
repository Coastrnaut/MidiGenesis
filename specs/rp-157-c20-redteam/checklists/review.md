# Red-team Review Requirements Checklist: RP-157 Red team C20

**Purpose**: Unit tests for the requirements of the C20 red-team review (blinding, preregistration, logging, screening, verification, audit fairness, outputs)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the work is done. Defaults used (no interaction): depth Standard, audience Author/lead reviewer.

## Requirement Completeness

- [ ] CHK001 - Are the blind inputs listed exhaustively, with the fields of lit/C20.json that may be read named? [Completeness, Spec §Blind inputs]
- [ ] CHK002 - Is a negation stated for every reason (R1..R4) and for the claim level? [Completeness, Spec §Negations]
- [ ] CHK003 - Are at least 8 queries preregistered for each reason, including failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §FR-002]
- [ ] CHK004 - Are all fields of a search-log line and a screening row defined? [Completeness, Spec §Key Entities]
- [ ] CHK005 - Are all evidence-entry fields required by the brief (identity, sha256, locator, method, finding, quote, direct, music_domain, bearing, limitations) specified? [Completeness, Spec §FR-005]
- [ ] CHK006 - Are the Phase 2 audit inputs (lit/C20.json, review files, argument node, counterarguments section) all named? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK007 - Is "direct" defined for a research-method claim like C20, distinct from the music and agent conventions? [Clarity, Spec §Assumptions]
- [ ] CHK008 - Are include/exclude criteria and allowed exclusion reasons stated? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Are the verdict categories (stands/narrow/concede/drop) defined with decision rules? [Clarity, Spec §Clarifications]
- [ ] CHK010 - Is "top hits" defined given the switch from OpenAlex to Crossref/DataCite? [Clarity, Spec §Clarifications]
- [ ] CHK011 - Is the wording against which stance is judged (original vs revised reason text) specified? [Clarity, Spec §FR-010]

## Requirement Consistency

- [ ] CHK012 - Is the source list consistent between the spec, plan and research decisions (Crossref, DataCite, Europe PMC, OpenAlex ID lookups only)? [Consistency, Spec §Preregistered queries]
- [ ] CHK013 - Are the query counts in SC-001 consistent with the preregistered lists (9 per reason, 8 claim-level)? [Consistency, Spec §SC-001]
- [ ] CHK014 - Is the downstream consumer feature (RP-137) named consistently across spec and contract? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK015 - Can ">= 15 hits screened per query" be checked from the log alone (summing sources per query)? [Measurability, Spec §SC-002]
- [ ] CHK016 - Is the quote-length limit (<15 words) measurable by a stated rule? [Measurability, Spec §SC-005]
- [ ] CHK017 - Is the base-rate computation (unique works per reason, irrelevant excluded from stance counts) specified? [Measurability, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK018 - Is behaviour defined when a query returns fewer than 15 hits? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 - Is behaviour defined when an included work has no open-access full text? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 - Is behaviour defined when OpenAlex ID lookups also return 429? [Edge Case, Spec §Edge Cases]
- [ ] CHK021 - Is behaviour defined when lit/C20.json changes during the audit (concurrent Phase B agent)? [Edge Case, Spec §Edge Cases]
- [ ] CHK022 - Is it specified how representativeness is weighed (surveys/replications over single cases)? [Coverage, Spec §Clarifications]

## Non-Functional (integrity, privacy, provenance)

- [ ] CHK023 - Are key-handling constraints (bearer header only, never logged, no keyless evasion, no funds) stated? [Security, Spec §FR-009]
- [ ] CHK024 - Is the write-set limited and the read-only status of lit/C20.json, argument nodes and the ledger stated? [Spec §FR-008]
- [ ] CHK025 - Is the treatment of downloaded PDFs as untrusted data stated? [Gap]

## Dependencies & Assumptions

- [ ] CHK026 - Is the OpenAlex outage deviation and its effect on ranking quality required to be recorded? [Assumption, Spec §Preregistered queries]
- [ ] CHK027 - Is the assumption that the revised claim already concedes LLM nondeterminism recorded so the audit can mark findings as conceded vs unanswered? [Assumption, Spec §Blind inputs]

## Notes

- `/speckit-implement` reads this checklist but does not change markers.
