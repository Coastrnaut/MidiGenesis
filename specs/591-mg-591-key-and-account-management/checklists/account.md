# Key and account Requirements Quality Checklist: MG-591 Key and account management

**Purpose**: Reviewer-owned "unit tests for requirements" for key replace/test/remove, credential deletion, the
generated privacy summary, the local connection, privacy, keyboard access and evidence.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; not that the implementation is done.
Generated items are left unchecked. Depth: standard; audience: PR reviewer (the lead).

## Requirement Completeness

- [ ] CHK001 - Are replace, test and remove each specified with their success and failure outcomes? [Completeness, Spec §FR-002..FR-004]
- [ ] CHK002 - Is the meaning of "removal deletes the stored credential" specified including how deletion is confirmed? [Completeness, Spec §FR-004]
- [ ] CHK003 - Are all statements of "what is sent and to whom" enumerated (recipient, sent, not sent, key use, limits, retention)? [Completeness, Spec §User Story 2]
- [ ] CHK004 - Is the local connection lifecycle (set, detect, use, remove with token) fully specified? [Completeness, Spec §FR-005, FR-006]

## Requirement Clarity

- [ ] CHK005 - Is "accurate and checked" defined as a comparison against the request builder for each policy value? [Clarity, Spec §FR-007]
- [ ] CHK006 - Is the behaviour of "Test key" without a key check (MG-587 not wired) stated unambiguously? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is the page's entry point defined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 - Is the page consistent with the existing Models panel key controls (no conflicting key stores)? [Consistency, Spec §Dependency]
- [ ] CHK009 - Is detection on opening the page consistent with the MG-589 trigger rule and the offline default? [Consistency, Spec §Clarifications]
- [ ] CHK010 - Are the independence rules (removing one connection keeps the other) stated for both directions? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK011 - Can SC-001 be measured without touching the person's real key? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is SC-002 bounded to a finite set of statements and policy values? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Is a failed deletion (entry still present) covered as a reported failure? [Exception Flow, Spec §Edge Cases]
- [ ] CHK014 - Is an invalid stored key shape covered (state "invalid format")? [Edge Case, Spec §Key Entities]
- [ ] CHK015 - Is a non-loopback local address refused with a reason? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK016 - Is it stated where the key may and may not appear (files, logs, alerts, tooltips, accessible properties)? [Privacy, Spec §FR-009]
- [ ] CHK017 - Are keyboard reachability requirements specified for every page action? [Accessibility, Spec §SC-004]
- [ ] CHK018 - Is it stated that opening the page contacts nothing beyond the loopback detection? [No unintended network, Spec §Clarifications]
- [ ] CHK019 - Is the thread on which the key check runs specified so the window stays responsive? [Responsiveness, Gap]

## Dependencies and Assumptions

- [ ] CHK020 - Is the dependency on MG-587 for the real key check documented with the interim behaviour? [Dependency, Spec §Dependency]
- [ ] CHK021 - Is the retention text's source and check date carried through to the page? [Traceability, Spec §Key Entities]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
