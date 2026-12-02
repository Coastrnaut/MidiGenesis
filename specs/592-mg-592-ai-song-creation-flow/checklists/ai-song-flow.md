# AI Song Flow Requirements Checklist: MG-592

**Purpose**: Reviewer-owned unit tests for the requirements of the AI song creation flow (save before display, real-provider plan path, fallback, human control, accessibility, regression).
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion satisfied; it does not mean implementation is done. Generated unchecked (depth: standard; audience: lead reviewer).

## Requirement Completeness

- [ ] CHK001 - Are all five steps and the record that makes each one durable enumerated? [Completeness, Spec §FR-002, Data model]
- [ ] CHK002 - Is the entry point's contract for the start screen (MG-586), menus and palette stated? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are the reuse targets (Brief, Plan card, Plan editor, Session, Approvals) named for each step? [Completeness, Spec §FR-005..007]
- [ ] CHK004 - Is it specified which provider generation uses after a model plan versus an offline plan? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "saved before display" defined per step (brief, request, plan, adoption, staged changes)? [Clarity, Spec §SC-002]
- [ ] CHK006 - Is "announced" fallback defined as visible text plus an assistive-technology notice? [Clarity, Spec §FR-008]
- [ ] CHK007 - Is the "real-provider plan" acceptance separated from the mocked automated evidence and the owner-capped real run? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 - Are the flow's approval rules consistent with the MG-330 composer session (base token, locks, branch) and MG-367 guided mode? [Consistency, Spec §FR-006/007]
- [ ] CHK009 - Is the single-authority rule for the flow step consistent with "no flow state stored"? [Consistency, Spec §FR-010]
- [ ] CHK010 - Is the composer-tab placement consistent with the MG-465 catalogue and MG-584's panel ownership? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 - Is SC-001's "3 actions" counted from a defined starting state (song open, brief written)? [Measurability, Spec §SC-001]
- [ ] CHK012 - Can SC-004 (main unchanged until approval) be observed from stored revisions? [Measurability, Spec §SC-004]

## Scenario Coverage

- [ ] CHK013 - Are recovery requirements given for close/reopen at each step? [Recovery, Spec §User Story 3]
- [ ] CHK014 - Are cancel requirements given for a request in flight and for running generation? [Exception, Spec §Edge Cases]
- [ ] CHK015 - Is a restored composer session with open proposals addressed? [Coverage, Spec §Edge Cases]

## Edge Case Coverage

- [ ] CHK016 - Are no-song, invalid-brief, busy and invalid-edit cases covered with the stated reaction? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK017 - Are threading rules (sends and roles off the GUI thread, stores on it) stated? [Non-functional, Spec §NFR-001]
- [ ] CHK018 - Are keyboard and screen-reader requirements stated for every step control? [Accessibility, Spec §FR-011]
- [ ] CHK019 - Is zero network in tests and mock labelling required? [Privacy, Spec §NFR-002]
- [ ] CHK020 - Is the privacy of the request content (brief only) inherited from MG-593 stated? [Privacy, Gap]

## Dependencies & Assumptions

- [ ] CHK021 - Are the parallel features (MG-586..MG-590) and their seams documented? [Dependency, Spec §Assumptions]
- [ ] CHK022 - Is the sequencing divergence with MG-593 recorded? [Traceability, Spec §Sequencing note]
- [ ] CHK023 - Are regression expectations for existing composer panels and entry points stated? [Regression, Spec §FR-012]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. CHK020: the request content is the MG-593 rule (brief and MGL reference only); stated in the plan summary.
