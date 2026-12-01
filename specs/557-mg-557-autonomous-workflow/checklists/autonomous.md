# Autonomous Workflow Requirements Checklist: MG-557 Autonomous workflow

**Purpose**: Unit tests for the requirements of the scripted autonomous journey (limit, cancellation, promotion)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated
unchecked for the lead (autonomous run; depth standard; audience PR reviewer). `/speckit-implement` reads checklist
state but does not modify markers.

## Requirement Completeness

- [ ] CHK001 Are the limit, start, cancellation and promotion all specified as the person's steps? [Completeness, Spec §FR-002]
- [ ] CHK002 Is the request limit value and why it stops the run before the plan ends specified? [Completeness, Clarifications]
- [ ] CHK003 Are the expected counts of admitted and refused requests specified? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 Is "provider call" defined in a way that is observable without a provider? [Clarity, Clarifications]
- [ ] CHK005 Is "no main overwrite" defined by parentage and content after the promotion? [Clarity, Clarifications]
- [ ] CHK006 Is the promotion path (branch merge) and the reason for not using the session's own Promote stated? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK007 Is the promotion rule consistent with AutoCreator section 6 (no changes to main until the person promotes)? [Consistency]
- [ ] CHK008 Is the MOCK labelling consistent with the constitution (mocks never count as models; nothing sent)? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 Can SC-001..SC-004 be decided from the recorded report alone? [Measurability, Spec §SC]

## Scenario Coverage

- [ ] CHK010 Is the post-cancellation request attempt required with its expected refusal? [Coverage, Spec §US1]
- [ ] CHK011 Is the limit-stop scenario distinguished from the cancellation scenario? [Coverage, Spec §FR-003]

## Edge Case Coverage

- [ ] CHK012 Are the confirmation dialog, the gap for the session's Promote and unexpected dialogs addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK013 Is "no network object, no provider" a run condition? [Security, Spec §Assumptions]
- [ ] CHK014 Is keyboard access represented for the limit entry and the composer tabs? [Accessibility, Plan §Design]

## Dependencies & Assumptions

- [ ] CHK015 Is the dependence on the MG-369 session promotion and the absence of an offline executor documented? [Dependency, Spec §Assumptions]

## Notes

- 15 items, all unchecked for the lead.
