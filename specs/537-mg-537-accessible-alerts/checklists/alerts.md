# Alert Requirements Checklist: MG-537 Accessible alerts

**Purpose**: Reviewer-owned unit tests for the MG-537 requirements
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/alerts.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied. Items are left unchecked for the lead.

## Completeness

- [x] CHK001 - Are all three alert kinds (save, provider/network, approval) defined with their triggers? [Completeness, Spec §FR-001..FR-003, Contract]
- [x] CHK002 - Is the alert text specified for each trigger, including the retry path for save failures? [Completeness, Contract]
- [x] CHK003 - Is the visible status text requirement stated for every alert? [Spec §FR-004, SC-002]

## Clarity

- [x] CHK004 - Is the choice between assertive and polite defined per trigger? [Clarity, Spec §Clarifications, Research §Decision 2]
- [x] CHK005 - Is "without stealing focus" defined measurably (0 focus changes, no window opened)? [Clarity, Spec §FR-004, SC-001]
- [x] CHK006 - Is repeat suppression defined precisely (same kind, same text as the previous alert)? [Clarity, Spec §FR-005]

## Consistency

- [x] CHK007 - Is the alert delivery consistent with the MG-525 transport announcements (same no-focus rule)? [Consistency, Spec §Context]
- [x] CHK008 - Is the fallback when announcements are unavailable consistent between spec and plan? [Consistency, Spec §Clarifications, Plan §Summary]

## Coverage and Edge Cases

- [x] CHK009 - Are the no-assistive-technology case, bursts of alerts and hidden panels addressed? [Coverage, Spec §Edge Cases]
- [x] CHK010 - Is recovery after a save failure covered as its own alert? [Recovery, Spec §US1]
- [x] CHK011 - Is the zero-approvals transition defined? [Edge Case, Spec §US3]

## Non-Functional, Privacy, Evidence

- [x] CHK012 - Is it stated that alert text carries no prompts, payloads or keys and is never logged or persisted? [Privacy, Spec §Clarifications]
- [x] CHK013 - Is the history size bounded and memory-only? [Spec §FR-005, Data model]
- [x] CHK014 - Is the evidence limited to Qt events and status text, with screen-reader speech deferred to MG-540? [Assumption, Spec §Assumptions]
- [x] CHK015 - Are regression suites (autosave, composer session, playback accessibility, naming) named? [Spec §NFR-002]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; ID-keyed accessible note list, system text scale and motion follow, de-duplicated accessible alerts and live keyboard reference cross-checked against tests.
