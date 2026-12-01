# Motion Requirements Checklist: MG-536 Reduced motion

**Purpose**: Reviewer-owned unit tests for the MG-536 requirements
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied. Items are left unchecked for the lead.

## Completeness

- [x] CHK001 - Are all animated effects that reduced motion turns off enumerated (6 effects plus dock animation)? [Completeness, Spec §FR-001]
- [x] CHK002 - Are both preferences' keys, defaults and write timing specified? [Completeness, Spec §FR-003, FR-004, Data model]
- [x] CHK003 - Is the keyboard path for Follow playhead specified and its access key checked against the View menu? [Spec §Clarifications]

## Clarity

- [x] CHK004 - Is "non-essential animation" defined so that it can be listed and tested? [Clarity, Spec §FR-001, FR-005]
- [x] CHK005 - Is "follow" defined for each view it affects (shared playhead, layered rolls) and its relation to the roll's own F key? [Clarity, Spec §FR-004, Edge Cases]

## Consistency

- [x] CHK006 - Is the independence of reduce motion and follow stated consistently in spec and plan? [Consistency, Spec §Clarifications, Plan §Summary]
- [x] CHK007 - Is the Save layout behaviour consistent with immediate storage (same key)? [Consistency, Research §Decision 3]

## Acceptance Criteria and Coverage

- [x] CHK008 - Can "no required animation for task feedback" be measured (object scan with 0 findings)? [Measurability, Spec §SC-003]
- [x] CHK009 - Is persistence across restart measurable without Save layout? [Measurability, Spec §SC-002]
- [x] CHK010 - Are unreadable system settings and non-Windows platforms addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Is the behaviour of a live Windows change while running stated as a non-goal? [Coverage, Spec §Non-goals]

## Non-Functional, Dependencies, Evidence

- [x] CHK012 - Is it stated that the system value is read only and nothing leaves the machine? [Spec §NFR-001, Assumptions]
- [x] CHK013 - Are regression suites (studio, keyboard map, naming, ux) named? [Spec §NFR-002]
- [x] CHK014 - Is the evidence limited to flags and object scans, with a person's review deferred to MG-540? [Assumption, Spec §Non-goals]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; ID-keyed accessible note list, system text scale and motion follow, de-duplicated accessible alerts and live keyboard reference cross-checked against tests.
