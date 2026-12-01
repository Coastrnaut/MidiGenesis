# Handoff Safety Requirements Checklist: MG-461 Provider handoff UI

**Purpose**: Reviewer audit of requirement quality for moving unfinished work between providers: no resending,
consent and budget rechecks, privacy of the context preview (standard depth, lead review before gating).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; generated unchecked.

## Requirement Completeness

- [x] CHK001 - Is every task classification (switch and each keep reason) enumerated with its condition? [Completeness, Spec §FR-002]
- [x] CHK002 - Are the budget conditions that refuse a handoff (no budget, too few requests, cost limit reached) all specified? [Completeness, Spec §FR-006]
- [x] CHK003 - Is the content of the context preview (which task, which fields, size and hash) specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Is "no resending completed tasks" defined in terms of task states and assignments? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK005 - Is "rechecked" defined as happening at the moment of handoff (not only at preview)? [Clarity, Spec §FR-005, FR-006]
- [x] CHK006 - Is the minimum budget rule (one request per moving task) stated as an assumption with its limitation? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK007 - Is the reassignable-state rule consistent with MG-360 and the MG-494 unresolved-request refusal? [Consistency, Spec §Clarifications]
- [x] CHK008 - Is the context preview consistent with what a provider would receive (MG-361 context, not a conversation)? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK009 - Can SC-001..SC-004 be measured from stored assignment records and the request census? [Measurability]

## Scenario Coverage

- [x] CHK010 - Are declined consent, missing consent gate and offline (no consent) all covered? [Coverage, Spec §US3]
- [x] CHK011 - Is the partial-failure path (a task switched before a later failure) specified? [Coverage, Exception Flow, Spec §Edge Cases]
- [x] CHK012 - Are offline-only roles and same-profile tasks addressed? [Coverage, Spec §FR-002]

## Non-Functional Requirements

- [x] CHK013 - Is the privacy property of the preview (no title, no conversation, minimized scope) stated? [Privacy, Spec §US2]
- [x] CHK014 - Is "nothing sent by preview or handoff" stated as a requirement? [Coverage, Spec §FR-007, SC-002]
- [x] CHK015 - Are person-only use and read-only refusal required? [Security, Spec §FR-008]
- [x] CHK016 - Are keyboard access and accessible names required for every control? [Accessibility, Spec §FR-009]

## Dependencies & Assumptions

- [x] CHK017 - Is the dependency on the host's MG-486 consent gate (and the meaning of a missing gate) documented? [Assumption, Spec §Assumptions]
- [x] CHK018 - Are MG-360/361/485/494 named as the authorities reused? [Dependency, Spec §Design basis]

## Notes

- Items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted mocks and offline engine only; widgets undocked pending MG-466 placement
