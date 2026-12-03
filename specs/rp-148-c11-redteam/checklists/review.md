# Red-team Requirements Quality Checklist: RP-148 Red team C11

**Purpose**: Validate that the red-team requirements (blindness, preregistration, screening, verification, audit, verdicts) are complete, clear and measurable before implementation
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirements-quality criterion satisfied; it does not mean the work is done. `/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Are the blind inputs enumerated exactly (fields and files) so the boundary of Phase 1 is unambiguous? [Completeness, Spec §Blind inputs, FR-001] (Met: Blind inputs section and FR-001: claim_text, revised_claim, reason text and revised_text, scope.md)
- [x] CHK002 - Is a negation stated for every reason (R1..R4) and for the claim level, each naming the evidence type that would establish it? [Completeness, Spec §Negations] (Met: Negations section: N1-N4 and claim level, each naming the evidence type)
- [x] CHK003 - Are at least 8 queries preregistered per reason, including failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002] (Met: Preregistered queries: 9 per reason with failure, null-result, replication, limitation, survey and neutral terms; FR-002)
- [x] CHK004 - Are the Phase 2 inputs (lit/C11.json, review files, argument node, counterarguments section) listed? [Completeness, Spec §User Story 2] (Met: User Story 2 and FR-007: lit/C11.json, review files, argument node C11, counterarguments C11 section (Input))
- [x] CHK005 - Are all fields of an evidence entry specified, including direct and music_domain? [Completeness, Spec §Key Entities, FR-005] (Met: Key Entities Evidence entry and FR-005: identity, cache hash, locator, method, finding, quote, direct, music_domain)

## Requirement Clarity

- [x] CHK006 - Is "top hits" defined by a stated ranking and a numeric minimum per query? [Clarity, Spec §Assumptions, FR-004] (Met: Assumptions and checklist-review Clarification: source relevance order, at least 15 per query (Crossref rows 20 plus DataCite after the 429))
- [x] CHK007 - Is "direct" defined for a provider/evaluation-infrastructure claim rather than only for music claims? [Clarity, Spec §Clarifications] (Met: Clarification 4 and Assumptions: direct = tested on LLMs served through APIs or local runtimes)
- [x] CHK008 - Are the four verdict values defined with decision rules that a second reviewer could apply? [Clarity, Spec §Clarifications] (Met: Clarification 3: decision rule for stands, narrow, concede and drop)
- [x] CHK009 - Is the wording against which stance is judged (original vs revised reason text) stated? [Clarity, Spec §Clarifications] (Met: Clarification 2 and Assumptions: original reason text; revised-text concessions noted in the audit)

## Requirement Consistency

- [x] CHK010 - Do the write-set limits (FR-008) agree with the outputs listed in the plan and contract? [Consistency, Spec §FR-008] (Met: FR-008, plan.md Constraints and Outputs, contracts/redteam-output.md list the same three lit files plus docs/pdf)
- [x] CHK011 - Are base-rate keys (R1..R4 plus claim) consistent between spec clarifications and the output schema? [Consistency, Spec §Clarifications] (Met: Clarification 5 and data-model.md RedteamC11 base_rate{R1..R4, claim})

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-005 each objectively checkable from the output files alone? [Measurability, Spec §Success Criteria] (Met: SC-001..SC-005 are counts over the three output files (queries, screened rows, evidence entries, verdicts, parse and quote length))
- [x] CHK013 - Is the quote-length limit stated as a countable threshold? [Measurability, Spec §SC-005] (Met: SC-005: no quote of 15 words or more)

## Scenario & Edge Case Coverage

- [x] CHK014 - Is the handling of works without open-access full text specified (screen but not verified evidence)? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: no OA PDF = screened, not verified evidence, reported as a lead)
- [x] CHK015 - Is the handling of fewer than 15 hits and of duplicate hits within a reason specified? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: fewer than 15 hits screened in full and logged; duplicates recorded once per reason)
- [x] CHK016 - Is the case "no verified opposing evidence found for a reason" covered by an explicit reporting rule? [Coverage, Spec §SC-003] (Met: SC-003 and checklist-review Clarification: empty evidence plus base_rate_comment naming the queries)
- [x] CHK017 - Is it specified how targeted title lookups beyond preregistered queries are logged so they are not mistaken for preregistered searches? [Gap, Plan §research] (Met: checklist-review Clarification: datacite-title, datacite-doi and verify lines, named in search_note)

## Non-Functional (security, provenance)

- [x] CHK018 - Is the API-key handling requirement (header only, never logged or stored) stated? [Security, Spec §FR-009] (Met: FR-009: bearer header only, never printed, logged or stored; no keyless call on 429)
- [x] CHK019 - Are prohibited sources and actions (Semantic Scholar, paywall bypass, paid/LLM APIs, git writes) stated? [Non-Functional, Plan §Constraints] (Met: plan.md Constraints: no LLM or paid APIs, no Semantic Scholar, no paywall or bot-check bypass (added in checklist review), no git writes)

## Dependencies & Assumptions

- [x] CHK020 - Is the dependency on downstream RP-128 (which must answer every finding) documented? [Dependency, Spec §User Story 1] (Met: User Story 1 and contracts/redteam-output.md Consumers: RP-128 must answer every must_answer and audit finding)

## Notes
- Reviewed 2026-12-03 (checklist pass): all items met; spec/plan fixes noted inline.
