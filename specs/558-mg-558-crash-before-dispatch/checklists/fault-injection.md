# Fault-injection Requirements Checklist: MG-558 Crash before dispatch

**Purpose**: Reviewer-owned check of the quality of the MG-558 requirements (crash points, no automatic network, budget,
lock/revision invariants, durability, human control, privacy, evidence labelling).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation
is complete. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Is every kill point named with its exact last acknowledged write and the first write it precedes? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the content of the "acknowledged state" enumerated (song, history, locks, sessions, tasks, attempts, budget)? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the expected classification after reopening specified for each kill point, including the person's choices and explanation? [Completeness, Spec §FR-005]
- [x] CHK004 - Are requirements for the person's explicit decision after reopening (send, acknowledged retry, refusal) defined? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "transport attempt" defined so that zero attempts is objectively countable? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "reopen" tied to one defined startup path rather than any recovery routine? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the budget figure that must not change named precisely (one charge per attempt across both views)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 - Is the "never sent, nothing charged" wording of K1 consistent with the conservative charge the budget ledger keeps for an open reservation? [Consistency, Conflict, Spec §FR-005/§FR-006]
- [x] CHK009 - Are the K2 and K3 expectations consistent with the commit-protocol rule that a crash around dispatch is uncertain? [Consistency, Spec §Design basis]

## Acceptance Criteria Quality

- [x] CHK010 - Are the success criteria countable per kill point (lost, duplicated, attempts, classification)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK011 - Is the sensitivity requirement specific about which defects must be detected? [Measurability, Spec §FR-008, §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are repeated reopen and read-only second-instance reopen addressed? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is a crash before the intent commit explicitly delegated to existing coverage with a reference? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Are agents excluded from deciding about the recovered request? [Coverage, Spec §FR-007]

## Non-Functional Requirements

- [x] CHK015 - Is offline operation required with providers limited to labelled scripted mocks behind the production chain? [Security, Spec §FR-009]
- [x] CHK016 - Are privacy limits for evidence (no prompt text, keys or personal paths in logs) stated or inherited? [Privacy, Gap]
- [x] CHK017 - Is the process-kill versus power-cut limitation stated with the owner-pending step named? [Honesty, Spec §FR-010]

## Dependencies and Assumptions

- [x] CHK018 - Are the reused authorities (journal, ledger, factory, startup recovery, resume routing) named so a found defect is fixed at its owner? [Dependency, Spec §Non-goals]
- [x] CHK019 - Is the unrecorded predecessor MG-557 recorded as a divergence, not a blocker? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; process-kill simulations, not power cuts (MG-351 owner step); F1-F4 fixed with regression tests
