# Collaborative Workflow Requirements Checklist: MG-556 Collaborative workflow

**Purpose**: Unit tests for the requirements of the scripted collaborative journey (milestones, draft, protection)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement-quality criterion satisfied. Generated
unchecked for the lead (autonomous run; depth standard; audience PR reviewer). `/speckit-implement` reads checklist
state but does not modify markers.

## Requirement Completeness

- [x] CHK001 Are the plan approval, policy choice, milestone approvals and the reopen all specified as steps? [Completeness, Spec §FR-002]
- [x] CHK002 Is "partial approval" defined (which milestones approved, which left open)? [Completeness, Clarifications]
- [x] CHK003 Is the draft's expected content defined (one version per staged result)? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 Is "main remains protected" defined by observable checks at named moments? [Clarity, Clarifications]
- [x] CHK005 Is "draft persists" defined by values compared before closing and after reopening? [Clarity, Clarifications]
- [x] CHK006 Is the origin of the milestones (the studio's own suggestion) stated? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK007 Is the draft-only rule consistent with AutoCreator section 6 (agents never write main; merge is explicit)? [Consistency]
- [x] CHK008 Is the MOCK labelling consistent with the constitution rule that mocks never count as models? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Can SC-001..SC-004 be decided from the recorded report alone? [Measurability, Spec §SC]

## Scenario Coverage

- [x] CHK010 Is the recovery scenario (close and reopen mid-collaboration) covered with persistence checks? [Coverage, Spec §US2]
- [x] CHK011 Is the exclusion of the merge step justified and documented? [Coverage, Clarifications]

## Edge Case Coverage

- [x] CHK012 Are refused milestone decisions, out-of-view tabs and unexpected dialogs addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK013 Is "no provider contact" a run condition? [Security, Spec §Assumptions]
- [x] CHK014 Is keyboard access to the composer tabs represented? [Accessibility, Spec §Edge Cases]

## Dependencies & Assumptions

- [x] CHK015 Is the absence of an in-app offline executor documented as the reason for the MOCK agent? [Assumption, Spec §Assumptions]

## Notes

- 15 items, all unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; scripted journeys and recorded-evidence tooling; owner-pending items listed as pending; release on hold
