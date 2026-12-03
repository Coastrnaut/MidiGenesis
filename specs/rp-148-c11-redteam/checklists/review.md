# Red-team Requirements Quality Checklist: RP-148 Red team C11

**Purpose**: Validate that the red-team requirements (blindness, preregistration, screening, verification, audit, verdicts) are complete, clear and measurable before implementation
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirements-quality criterion satisfied; it does not mean the work is done. `/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [ ] CHK001 - Are the blind inputs enumerated exactly (fields and files) so the boundary of Phase 1 is unambiguous? [Completeness, Spec §Blind inputs, FR-001]
- [ ] CHK002 - Is a negation stated for every reason (R1..R4) and for the claim level, each naming the evidence type that would establish it? [Completeness, Spec §Negations]
- [ ] CHK003 - Are at least 8 queries preregistered per reason, including failure, null-result, replication, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002]
- [ ] CHK004 - Are the Phase 2 inputs (lit/C11.json, review files, argument node, counterarguments section) listed? [Completeness, Spec §User Story 2]
- [ ] CHK005 - Are all fields of an evidence entry specified, including direct and music_domain? [Completeness, Spec §Key Entities, FR-005]

## Requirement Clarity

- [ ] CHK006 - Is "top hits" defined by a stated ranking and a numeric minimum per query? [Clarity, Spec §Assumptions, FR-004]
- [ ] CHK007 - Is "direct" defined for a provider/evaluation-infrastructure claim rather than only for music claims? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Are the four verdict values defined with decision rules that a second reviewer could apply? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Is the wording against which stance is judged (original vs revised reason text) stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK010 - Do the write-set limits (FR-008) agree with the outputs listed in the plan and contract? [Consistency, Spec §FR-008]
- [ ] CHK011 - Are base-rate keys (R1..R4 plus claim) consistent between spec clarifications and the output schema? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK012 - Are SC-001..SC-005 each objectively checkable from the output files alone? [Measurability, Spec §Success Criteria]
- [ ] CHK013 - Is the quote-length limit stated as a countable threshold? [Measurability, Spec §SC-005]

## Scenario & Edge Case Coverage

- [ ] CHK014 - Is the handling of works without open-access full text specified (screen but not verified evidence)? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the handling of fewer than 15 hits and of duplicate hits within a reason specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is the case "no verified opposing evidence found for a reason" covered by an explicit reporting rule? [Coverage, Spec §SC-003]
- [ ] CHK017 - Is it specified how targeted title lookups beyond preregistered queries are logged so they are not mistaken for preregistered searches? [Gap, Plan §research]

## Non-Functional (security, provenance)

- [ ] CHK018 - Is the API-key handling requirement (header only, never logged or stored) stated? [Security, Spec §FR-009]
- [ ] CHK019 - Are prohibited sources and actions (Semantic Scholar, paywall bypass, paid/LLM APIs, git writes) stated? [Non-Functional, Plan §Constraints]

## Dependencies & Assumptions

- [ ] CHK020 - Is the dependency on downstream RP-128 (which must answer every finding) documented? [Dependency, Spec §User Story 1]
