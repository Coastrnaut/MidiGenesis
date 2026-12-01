# Revision Request Requirements Quality Checklist: MG-505

**Purpose**: Reviewer audit of the MG-505 requirements (parent and base preserved, validated output, saved before dispatch, consent and session gates, no silent resend, minimized payload, durability, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked.

## Requirement Completeness

- [ ] CHK001 - Are both routes (typed offline edit, request in words) and their required fields specified? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the order "request stored, then applied or sent" stated explicitly? [Completeness, Spec §FR-002, §Clarifications]
- [ ] CHK003 - Are all states of a request (saved, uncertain, stored, refused, failed) defined? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK004 - Is "preserve parent and base" defined as measurable byte-identity of the parent and unchanged base/main? [Clarity, Spec §FR-003, §SC-001]
- [ ] CHK005 - Are the validation layers (region on parent, task scope and locks on base, not equal to parent) enumerated? [Clarity, Spec §FR-004]
- [ ] CHK006 - Is the payload minimization rule (region notes only; personal records only when included) precise? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK007 - Is "who sends" consistent with the offline-core constitution (host provider path, never this feature)? [Consistency, Spec §NFR-001, §Clarifications]
- [ ] CHK008 - Is the inclusion of annotation notes and preference reasons consistent with MG-503/MG-504 privacy rules? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK009 - Are refusal cases measurable as "no child stored" and "no send record"? [Measurability, Spec §SC-002, §SC-004]
- [ ] CHK010 - Is "no automatic resend" demonstrable after a reopen? [Measurability, Spec §FR-007, §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are input refusals (text, region, edit counts, profile) listed? [Coverage, Spec §Edge Cases]
- [ ] CHK012 - Are a failed provider reply and a reply outside the region specified? [Coverage, Spec §Edge Cases, §Clarifications]
- [ ] CHK013 - Is a changed payload between saving and sending addressed? [Edge Case, Spec §Clarifications]
- [ ] CHK014 - Are crash windows (after dispatch, between child and outcome) addressed? [Recovery, Gap]

## Non-Functional Requirements

- [ ] CHK015 - Is the absence of real provider calls in tests stated? [Evidence, Spec §NFR-002]
- [ ] CHK016 - Are keyboard access and spoken names required for the panel, including the consent step? [Accessibility, Spec §FR-009]

## Dependencies, Regression and Evidence

- [ ] CHK017 - Are inline correction, region instructions and candidate storage named as unchanged with their tests as regression proof? [Regression, Spec §Assumptions]
- [ ] CHK018 - Is lock and revision invariance (no main write, base unchanged) explicit? [Coverage, Spec §FR-003]

## Notes

- Agent review pass 2026-12-01: CHK014 resolved in plan.md (thread and transaction boundaries list both crash windows). Items left unchecked for the lead.
