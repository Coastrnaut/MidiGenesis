# Fault-injection Requirements Checklist: MG-561 Crash during approval

**Purpose**: Reviewer-owned check of the quality of the MG-561 requirements (all-or-nothing approval, monotonic no-loss
rule, approve-again, locks, sensitivity, labelling).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation
is complete. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are the "old" and "new" whole states defined by every observable component (head, versions, decisions, task statuses, inbox)? [Completeness, Spec §Clarifications, §FR-003]
- [x] CHK002 - Is the set of kill points defined exhaustively (every statement of every write transaction, both phases, plus the acknowledged point)? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK003 - Is the person's follow-up after an old-state reopen specified with its expected result? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 - Is "no acknowledged lost commit" stated as an objective rule (ack point new; monotonic sequence)? [Clarity, Spec §FR-004]
- [x] CHK005 - Is "half-applied" defined as any mixture of old and new components? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 - Is the whole-state oracle consistent with the commit protocol's single approval transaction (autocreator.md section 5 item 3)? [Consistency, Spec §Design basis]
- [x] CHK007 - Are the lock requirements consistent with MG-558..MG-560 (summary and locked material unchanged)? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK008 - Are SC-001..SC-004 countable over the sweep? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage

- [x] CHK009 - Are stale approvals and concurrent edits explicitly delegated (MG-454, MG-565)? [Coverage, Spec §Edge Cases, §Non-goals]
- [x] CHK010 - Is the reopen required both raw and through the studio startup? [Coverage, Spec §FR-003, §FR-006]

## Non-Functional Requirements

- [x] CHK011 - Is the process-kill versus power-cut limitation stated, with no provider involved? [Honesty, Spec §FR-008]

## Dependencies and Assumptions

- [x] CHK012 - Are the reused components (guided mode, candidates, approval inbox, statement hook) named? [Dependency, Spec §Design basis]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; process-kill simulations, not power cuts (MG-351 owner step); F1-F4 fixed with regression tests
