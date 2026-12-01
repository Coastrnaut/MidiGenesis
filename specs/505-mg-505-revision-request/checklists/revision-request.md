# Revision Request Requirements Quality Checklist: MG-505

**Purpose**: Reviewer audit of the MG-505 requirements (parent and base preserved, validated output, saved before dispatch, consent and session gates, no silent resend, minimized payload, durability, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked.

## Requirement Completeness

- [x] CHK001 - Are both routes (typed offline edit, request in words) and their required fields specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the order "request stored, then applied or sent" stated explicitly? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK003 - Are all states of a request (saved, uncertain, stored, refused, failed) defined? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK004 - Is "preserve parent and base" defined as measurable byte-identity of the parent and unchanged base/main? [Clarity, Spec §FR-003, §SC-001]
- [x] CHK005 - Are the validation layers (region on parent, task scope and locks on base, not equal to parent) enumerated? [Clarity, Spec §FR-004]
- [x] CHK006 - Is the payload minimization rule (region notes only; personal records only when included) precise? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK007 - Is "who sends" consistent with the offline-core constitution (host provider path, never this feature)? [Consistency, Spec §NFR-001, §Clarifications]
- [x] CHK008 - Is the inclusion of annotation notes and preference reasons consistent with MG-503/MG-504 privacy rules? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK009 - Are refusal cases measurable as "no child stored" and "no send record"? [Measurability, Spec §SC-002, §SC-004]
- [x] CHK010 - Is "no automatic resend" demonstrable after a reopen? [Measurability, Spec §FR-007, §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are input refusals (text, region, edit counts, profile) listed? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Are a failed provider reply and a reply outside the region specified? [Coverage, Spec §Edge Cases, §Clarifications]
- [x] CHK013 - Is a changed payload between saving and sending addressed? [Edge Case, Spec §Clarifications]
- [x] CHK014 - Are crash windows (after dispatch, between child and outcome) addressed? [Recovery, Gap]

## Non-Functional Requirements

- [x] CHK015 - Is the absence of real provider calls in tests stated? [Evidence, Spec §NFR-002]
- [x] CHK016 - Are keyboard access and spoken names required for the panel, including the consent step? [Accessibility, Spec §FR-009]

## Dependencies, Regression and Evidence

- [x] CHK017 - Are inline correction, region instructions and candidate storage named as unchanged with their tests as regression proof? [Regression, Spec §Assumptions]
- [x] CHK018 - Is lock and revision invariance (no main write, base unchanged) explicit? [Coverage, Spec §FR-003]

## Notes

- Agent review pass 2026-12-01: CHK014 resolved in plan.md (thread and transaction boundaries list both crash windows). Items left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured metrics with uncertainty, no aggregate score; mock providers only; panels undocked pending MG-511 journey
