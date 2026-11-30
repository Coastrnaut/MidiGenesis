# Composer Session UI Requirements Quality Checklist: MG-221

**Purpose**: Reviewer-owned unit tests for the MG-221 requirements (approvals through the state, offline default, consent, accessibility, cancellation, offscreen tests)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [x] CHK001 - Are all displayed elements (plan, findings with bars/tracks, proposals with decision/status/footprint, run log, budgets) specified? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK002 - Are both session sources (brief, MGL plan) and their project origin defined? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK003 - Are refusal cases (no plan, invalid plan, running session, not-awaiting rows) enumerated? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK004 - Is "one undo step per approval" defined with its label? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK005 - Is the provider gating order (ticked, available, consent) unambiguous? [Clarity, Spec §FR-004]
- [x] CHK006 - Is cancellation while awaiting plan approval defined, including what happens to the staged plan? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK007 - Is the panel's approval path consistent with "the coordinator never approves" (MG-218)? [Consistency, Spec §FR-003]
- [x] CHK008 - Are offline-default statements consistent across stories, requirements and assumptions? [Consistency, Spec §US2, §FR-004]

## Acceptance Criteria Quality

- [x] CHK009 - Can SC-002 (zero requests without consent) be measured with a counting mock? [Measurability, Spec §SC-002]
- [x] CHK010 - Can SC-003 (accessible names for 100% of controls) be checked objectively? [Measurability, Spec §SC-003]

## Scenario Coverage

- [x] CHK011 - Are stale approvals after concurrent changes and revoked consent addressed? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Is the provider-unavailable scenario specified? [Coverage, Spec §US2]

## Non-Functional Requirements

- [x] CHK013 - Is the GUI-thread responsiveness requirement (background runs) stated? [Non-functional, Spec §FR-001]
- [x] CHK014 - Is the "never show windows or dialogs in tests" constraint stated? [Non-functional, Spec §FR-006]
- [x] CHK015 - Are mock providers required to be labelled as protocol tests, not real models? [Honesty, Spec §US2]

## Dependencies & Assumptions

- [x] CHK016 - Are dependencies on MG-171 consent, MG-172 provider settings, MG-202 and MG-218 documented? [Dependency, Plan]
- [x] CHK017 - Is the non-goal list (no proposal editing, no iteration from the panel) explicit? [Scope, Assumptions]

## Notes

- `/speckit-implement` reads this checklist but never toggles its markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; accessible names and offline/consent defaults cross-checked.
