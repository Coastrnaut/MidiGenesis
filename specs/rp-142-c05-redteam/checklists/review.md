# Red-team Review Checklist: RP-142 Red team C05

**Purpose**: Requirements-quality review of the RP-142 spec (blindness, preregistration, verification, audit, output schema)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the work is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 - Are the blind inputs enumerated exactly, including which version of lit/C05.json is read? [Completeness, Spec §Blind inputs] (Met: Blind inputs: listed C05.json fields at HEAD plus scope.md; matches blind_inputs in redteam-C05.json)
- [x] CHK002 - Is a negation stated for every one of the four reasons, with the evidence types that would establish it? [Completeness, Spec §Negations] (Met: Negations N1-N4 each with the evidence types that would establish them)
- [x] CHK003 - Are at least 8 queries per reason preregistered, covering failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §FR-002] (Met: FR-002 and Preregistered queries: 9 per reason with the required query types)
- [x] CHK004 - Are the Phase 2 inputs (C05.json, review files, argument node, counterarguments section) all named? [Completeness, Spec §FR-007] (Met: FR-007 names C05.json, review-round2/3 files, argument-nodes/C05.md and counterarguments.md)
- [x] CHK005 - Does the spec require base-rate counts on both sides per reason? [Completeness, Spec §FR-006] (Met: FR-006: screened, opposes, supports, mixed per reason (base_rate in redteam-C05.json))

## Requirement Clarity

- [x] CHK006 - Is "include" defined with objective criteria (topic, stance, OA full text)? [Clarity, Spec §Clarifications] (Met: Clarification 1: on-topic, stance opposes or mixed (or needed supports), open-access full text)
- [x] CHK007 - Are the four verdict values defined with decision rules? [Clarity, Spec §Clarifications] (Met: Clarification 3: stands, narrow, concede, drop with decision rules)
- [x] CHK008 - Is "direct" defined consistently with the paper convention for tool/agent versus music claims? [Clarity, Spec §Assumptions] (Met: Assumptions: tool/agent mechanisms direct in LLM agents or applications; music claims on symbolic music)
- [x] CHK009 - Is "strongest" opposing evidence ranked with an explicit ordering? [Clarity, Spec §Clarifications] (Met: Clarification 4: surveys and replications first, then direct, then music domain)

## Requirement Consistency

- [x] CHK010 - Do the screening columns in FR-004 match the contract and data model? [Consistency, Spec §FR-004] (Met: FR-004, contracts/redteam-output.md and data-model.md share the same seven columns)
- [x] CHK011 - Is the write-set in FR-009 consistent with the plan's outputs and the brief? [Consistency, Spec §FR-009] (Met: FR-009 and plan Constraints: spec dir, three red-team lit files, new PDFs)

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-005 measurable without judgement (counts, parse checks, word limits)? [Measurability, Spec §SC] (Met: SC-001..SC-005 are counts and parse checks)
- [x] CHK013 - Is the quote limit (under 15 words) stated as a checkable rule? [Measurability, Spec §SC-005] (Met: SC-005 and FR-005: quotes under 15 words)

## Scenario and Edge Case Coverage

- [x] CHK014 - Is behaviour defined when a query returns fewer than 15 hits or when no OA full text exists? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: screen all when fewer than 15; no OA full text means unverified)
- [x] CHK015 - Is behaviour defined when lit/C05.json changes during the run (concurrent agent)? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: audit HEAD and working copy (blind_ordering_note: identical at unblinding))
- [x] CHK016 - Is the case where no opposing evidence is found for a reason addressed? [Coverage, Spec §SC-003] (Met: SC-003: explicit statement when none found)

## Non-Functional (security, privacy, provenance)

- [x] CHK017 - Are key-handling rules (bearer header only, never logged) specified? [Security, Spec §FR-009] (Met: FR-009 and checklist-review Clarification: bearer header only, never logged, no keyless OpenAlex on 429)
- [x] CHK018 - Are prohibited sources and actions (Semantic Scholar, paywall bypass, LLM/paid APIs, git writes) listed? [Security, Spec §FR-009] (Met: FR-009: Semantic Scholar, paywall bypass, LLM or paid APIs, git writes excluded)

## Dependencies and Assumptions

- [x] CHK019 - Is the dependence on OpenAlex relevance ranking for "top 15" stated as an assumption? [Assumption, Spec §Assumptions] (Met: Assumptions: OpenAlex relevance ranking defines top 15)
- [x] CHK020 - Is the downstream consumer (RP-122) and its obligation to answer findings documented? [Dependency, Spec §User Story 1] (Met: User Story 1 and checklist-review Clarification: RP-122 and lit/C05.json redteam_response answer the findings)

## Notes

- Reviewed 2026-12-03 (checklist pass): all items met; spec/plan fixes noted inline (Clarifications marked "checklist review 2026-12-03").
