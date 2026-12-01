# Fault-injection Requirements Checklist: MG-559 Crash after dispatch

**Purpose**: Reviewer-owned check of the quality of the MG-559 requirements (kill points, uncertainty visibility, no
resend, no refund assumption, explicit retry, sensitivity, evidence labelling).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation
is complete. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Is each kill point named with what had left the computer and what had been stored at that instant? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK002 - Are the person-visible signs of an uncertain request (outcome, choices, explanation, overview item) all enumerated? [Completeness, Spec §FR-004]
- [x] CHK003 - Is the abandon path covered by the no-refund requirement, not only the reopen? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 - Is "no budget refund assumption" defined as a measurable comparison of the accounted figure and the ledger state? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "during the provider call" distinguished from "after the answer arrived" in observable terms? [Clarity, Spec §FR-001]

## Requirement Consistency

- [x] CHK006 - Is the treatment of a stored-but-uncommitted receipt consistent with the commit protocol (not claimed saved)? [Consistency, Spec §Design basis, §FR-002]
- [x] CHK007 - Are the retry rules consistent with MG-558 (acknowledgement required, exactly one attempt)? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK008 - Are SC-001..SC-004 countable per kill point without interpretation? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage

- [x] CHK009 - Is the boundary with MG-560 (kill after the receipt committed) stated? [Coverage, Spec §Edge Cases]
- [x] CHK010 - Are both ledger states (open and settled) covered by the no-refund rule? [Coverage, Spec §FR-005]

## Non-Functional Requirements

- [x] CHK011 - Are offline operation, labelled mocks and output privacy (no prompt text, no personal paths) required? [Security, Privacy, Spec §FR-008]
- [x] CHK012 - Is the process-kill versus power-cut limitation stated? [Honesty, Spec §Assumptions]

## Dependencies and Assumptions

- [x] CHK013 - Is the reuse of the MG-558 harness and the owning authorities (journal, ledger, recovery, resume routing) named? [Dependency, Spec §Design basis]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; process-kill simulations, not power cuts (MG-351 owner step); F1-F4 fixed with regression tests
