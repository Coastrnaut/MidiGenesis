# Worker Unavailable Requirements Checklist: MG-1741

**Purpose**: Requirements quality for refusal reasons, no automatic restart and accessibility when the worker is unavailable
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the worker that the feature covers named, with the processes it does not cover? [Completeness, Spec §Clarifications]
- [ ] CHK002 - Are all worker states (disabled, running, stopped, could not start) defined with what each surface shows? [Completeness, Spec §Key Entities]
- [ ] CHK003 - Is the way back to a working worker stated for the person? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK004 - Is the refusal code named exactly? [Clarity, Spec §FR-003]
- [ ] CHK005 - Is "unavailable" defined by observable text on the command, not by colour or a disabled look only? [Clarity, Spec §FR-006]
- [ ] CHK006 - Is it stated when the studio reads the worker state (no timer)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 - Do the refusal text, the command remark and the window row give the same reason? [Consistency, Spec §FR-002, §FR-003]
- [ ] CHK008 - Is "no automatic restart" consistent with scenario 5 (available again only after the person enables it)? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK009 - Are the success criteria measurable as counts or equalities (edits stored, refusals with reasons, score unchanged)? [Measurability, Spec §SC-001..003]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are mixed states (one stopped, one running extension) addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK011 - Is a worker stopping during a request addressed, with nothing written? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is the no-extension case kept distinct from the stopped-worker case? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [ ] CHK013 - Is a keyboard route for the command stated, and is it clear no new shortcut is added? [Accessibility, Plan §Constitution Check]
- [ ] CHK014 - Is it stated that no request is resent and no other provider or process is used instead? [Safety, Spec §FR-005]

## Dependencies & Assumptions

- [ ] CHK015 - Are the dependencies (MG-096, MG-120) and the unchanged sandbox rules recorded? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist; it does not change the markers.
