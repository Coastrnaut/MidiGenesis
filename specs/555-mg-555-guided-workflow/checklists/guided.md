# Guided Workflow Requirements Checklist: MG-555 Guided workflow

**Purpose**: Unit tests for the requirements of the scripted guided journey (approvals, rejection, resume)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated
unchecked for the lead (autonomous run; depth standard; audience PR reviewer). `/speckit-implement` reads checklist
state but does not modify markers.

## Requirement Completeness

- [x] CHK001 Are both approval stages (plan, candidate) and the rejection named as journey steps? [Completeness, Spec §FR-002]
- [x] CHK002 Is the expected sequence of stored decisions fully specified (subject, choice, actor, order)? [Completeness, Data model]
- [x] CHK003 Is the resume step specified with what must still be waiting after the reopen? [Completeness, Spec §US2]

## Requirement Clarity

- [x] CHK004 Is "main changes only when authorized" defined by observable head comparisons at each step? [Clarity, Spec §FR-003]
- [x] CHK005 Is the source of truth for "main" (workspace service, not the displayed song) stated? [Clarity, Clarifications]
- [x] CHK006 Is the MOCK agent's output (what it adds, where it stores it) defined precisely? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK007 Is the MOCK labelling consistent with the constitution rule that mocks never count as real models? [Consistency, Clarifications]
- [x] CHK008 Is the guided rule consistent with AutoCreator section 6 (every plan and change needs explicit approval)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Can SC-001..SC-004 be decided from the recorded report alone? [Measurability, Spec §SC]

## Scenario Coverage

- [x] CHK010 Is a rejection scenario required, with its effect on main and on the decision log? [Coverage, Spec §US1]
- [x] CHK011 Is the close/reopen (recovery) scenario required with persistence checks? [Coverage, Spec §US2]

## Edge Case Coverage

- [x] CHK012 Are refused decisions, an out-of-view tab and unexpected dialogs addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK013 Is "no provider contact" stated as a run condition (no network object, no provider)? [Security, Spec §Assumptions]
- [x] CHK014 Is keyboard access to the Approvals tab and its actions represented? [Accessibility, Clarifications]

## Dependencies & Assumptions

- [x] CHK015 Is the absence of an in-app offline executor for guided tasks documented as the reason for the MOCK agent? [Assumption, Spec §Assumptions]

## Notes

- 15 items, all unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted journeys and recorded-evidence tooling; owner-pending items listed as pending; release on hold
