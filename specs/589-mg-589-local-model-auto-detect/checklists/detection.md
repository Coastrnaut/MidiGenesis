# Local detection Requirements Quality Checklist: MG-589 Local model auto-detect

**Purpose**: Reviewer-owned "unit tests for requirements" covering loopback-only probing, embedding exclusion, the
65k-context Qwen setup, privacy, human control and evidence.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is
done. Generated items are left unchecked. Depth: standard; audience: PR reviewer (the lead).

## Requirement Completeness

- [ ] CHK001 - Are the exact hosts and ports that may be probed enumerated, including the rule for a configured non-loopback endpoint? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all probe triggers listed, with the plain-launch case stated as zero connections? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is every typed failure state named with its user-facing meaning? [Completeness, Spec §FR-008]
- [ ] CHK004 - Are the fields of an accepted offer that change provider settings fully listed, and those that must stay unchanged? [Completeness, Spec §FR-007]
- [ ] CHK005 - Is the order of model-list endpoints and the condition for falling back documented? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK006 - Is "short timeout" quantified per request and per whole run? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is "embedding model" defined by observable criteria (type and id rule)? [Clarity, Spec §FR-005]
- [ ] CHK008 - Is the choice of primary offer among several loaded chat models unambiguous? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Is "context unknown" behaviour for the OpenAI-compatible fallback specified, including when an offer is still made? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK010 - Is the loopback-only rule consistent with the MG-486 loopback consent policy ("require" asks first)? [Consistency, Spec §Edge Cases]
- [ ] CHK011 - Are the interim derivation values consistent with the existing local settings validation limits? [Consistency, Spec §FR-006]
- [ ] CHK012 - Is "results not persisted" consistent with saving an accepted offer as provider settings? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [ ] CHK013 - Can SC-001 (66048 tokens, zero manual entries) be verified from a fixture without a real server? [Measurability, Spec §SC-001]
- [ ] CHK014 - Is SC-003 (every request to 127.0.0.1) stated so it can be measured on recorded requests? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are token-protected servers (401/403) covered without exposing the token? [Coverage, Spec §FR-011]
- [ ] CHK016 - Are malformed, oversized and non-LM-Studio answers covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is cancellation of a running detection specified? [Coverage, Spec §FR-010]
- [ ] CHK018 - Is behaviour defined when the configured port equals the default port (no duplicate probe)? [Edge Case, Gap]

## Non-Functional Requirements

- [ ] CHK019 - Is it stated that no prompt, musical data or key is sent during detection? [Privacy, Spec §Non-goals]
- [ ] CHK020 - Are thread requirements (off the GUI thread) stated for studio use? [Performance, Spec §FR-010]
- [ ] CHK021 - Are keyboard and screen-reader requirements for presenting the offer assigned to the consuming screens (MG-586/MG-591)? [Accessibility, Assumption]
- [ ] CHK022 - Is the human-control rule (one explicit confirm, no automatic switch) explicit? [Human control, Spec §User Story 1]

## Dependencies and Assumptions

- [ ] CHK023 - Are the MG-585 acceptance and MG-588 derivation seams and their fail-closed defaults documented? [Dependency, Spec §Clarifications]
- [ ] CHK024 - Is the reliance on the owner-reported, undocumented `loaded_context_length` flagged as an assumption with a documented alternative? [Assumption, Spec §Assumptions]
- [ ] CHK025 - Is the rule that tests never contact the real LM Studio port documented as an evidence constraint? [Evidence, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
