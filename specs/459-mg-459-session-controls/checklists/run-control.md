# Run Control Requirements Checklist: MG-459 Session controls

**Purpose**: Reviewer audit of requirement quality for run controls, reopening without background work and truthful
status (standard depth, lead review before gating).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; generated unchecked.

## Requirement Completeness

- [x] CHK001 - Are availability rules and reasons specified for each of the five controls in every session status? [Completeness, Spec §FR-001, Data model]
- [x] CHK002 - Are the preconditions of Start defined per mode (plan approval, milestones, autonomous limits source)? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the content of the close record (checkpoint, running tasks, pending decisions, counts) specified? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 - Is "explicit resume" defined in terms of durable records rather than in-memory flags? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "truthful status" defined as actual counts per state with no percentage or estimate? [Clarity, Spec §FR-008]
- [x] CHK006 - Is it clear which reopened tasks become interrupted and which become uncertain? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK007 - Are pause/resume semantics consistent with MG-370 (completed tasks never rerun; uncertain untouched)? [Consistency, Spec §FR-003]
- [x] CHK008 - Is Save & close consistent with the rule that nothing is cancelled or completed by closing? [Consistency, Spec §Clarifications]
- [x] CHK009 - Is the autonomous start consistent with the MG-458 policy versions (current version's limits)? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK010 - Can "no background provider call on reopening" be measured objectively (journal and ledger census unchanged)? [Measurability, Spec §SC-001]
- [x] CHK011 - Is the gate behavior after reopening measurable for both "with" and "without" running tasks? [Measurability, Spec §SC-002, US2]

## Scenario Coverage

- [x] CHK012 - Are crash reopen (no Save & close) and normal close both covered? [Coverage, Recovery, Spec §US2]
- [x] CHK013 - Are declined and accepted cancel confirmations both specified? [Coverage, Spec §US1]
- [x] CHK014 - Are repeated reopen and repeated start addressed? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK015 - Are keyboard access and accessible reasons for disabled controls required? [Accessibility, Spec §FR-011]
- [x] CHK016 - Is person-only control use required for every control, including Save & close? [Security, Spec §FR-009]
- [x] CHK017 - Is the read-only behavior specified for every control? [Coverage, Spec §Edge Cases]

## Dependencies & Assumptions

- [x] CHK018 - Is the dependency on a future dispatcher for actually running tasks stated (controls start nothing)? [Assumption, Spec §Assumptions]
- [x] CHK019 - Is the handover of unknown-request decisions to MG-494 stated? [Dependency, Spec §Non-goals]

## Notes

- Items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted mocks and offline engine only; widgets undocked pending MG-466 placement
