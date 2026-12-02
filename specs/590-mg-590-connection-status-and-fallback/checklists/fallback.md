# Connection fallback Requirements Quality Checklist: MG-590 Connection status and fallback

**Purpose**: Reviewer-owned "unit tests for requirements" for the persistent status, announced fallback, Retry without
resend, accessibility, privacy and evidence.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; not that the implementation is done.
Generated items are left unchecked. Depth: standard; audience: PR reviewer (the lead).

## Requirement Completeness

- [ ] CHK001 - Are all five states and every cause shown in each state enumerated with their exact text? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is every failure kind assigned either to a connection consequence or to "request-level"? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Are the contents of a fallback announcement specified (continues offline, nothing resent, Retry)? [Completeness, Spec §FR-004]
- [ ] CHK004 - Is the source of status events in the running studio defined? [Completeness, Spec §FR-010]

## Requirement Clarity

- [ ] CHK005 - Is "one-click Retry" defined as a connection check of the same provider rather than a resend? [Clarity, Spec §FR-005]
- [ ] CHK006 - Is what Retry checks for each provider kind (local, Claude) specified, including the case without a checker? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "never silent" made measurable (announcement per fallback, no duplicate floods)? [Measurability, Spec §SC-001]

## Requirement Consistency

- [ ] CHK008 - Do the pause classes agree with the MG-493 failover decision (rate, spend, overload)? [Consistency, Spec §FR-006]
- [ ] CHK009 - Is the relation between the status-bar Retry and the MG-493 pause resolution (which stays pending) stated without conflict? [Consistency, Spec §User Story 2]
- [ ] CHK010 - Is "status not persisted" consistent with the Round 3 rule of no automatic provider contact on reopen? [Consistency, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are first-connection failures (while connecting) covered as well as failures after connected? [Coverage, Gap]
- [ ] CHK012 - Are Retry-while-checking, events after choosing offline and repeated identical failures specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is the consent-missing case defined with its own text and Retry behaviour? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK014 - Are keyboard reachability and accessible description requirements stated for the label and the Retry button? [Accessibility, Spec §FR-002]
- [ ] CHK015 - Is it stated that no status or announcement text carries provider messages, prompts or keys? [Privacy, Spec §FR-009]
- [ ] CHK016 - Is it stated that the feed must not change the provider chain layers or what is sent? [No unintended network, Spec §FR-010]
- [ ] CHK017 - Is the thread boundary for events arriving from provider jobs specified? [Reliability, Gap]

## Dependencies, Assumptions and Evidence

- [ ] CHK018 - Is the dependency on the MG-587 checker for Claude Retry documented as an assumption with its interim behaviour? [Assumption, Spec §Assumptions]
- [ ] CHK019 - Does SC-004 (every transition tested) have a transition table to trace against? [Traceability, Spec §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
