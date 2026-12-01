# Visualization Integration Requirements Quality Checklist: MG-481

**Purpose**: Unit tests for the requirements of MG-481 (task mapping, history preservation, no fabricated contributions, evidence honesty)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
Depth: standard; audience: lead reviewer (autonomous defaults, no interactive answers).

## Requirement Completeness

- [x] CHK001 - Is the seeded scenario defined with every required element (roles, candidates, conflict, failed and retried task, queue move, skip, role configuration, running tasks at close)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the list of views covered at integration time explicit, with unmerged ones named? [Completeness, Spec §FR-006, §Clarifications]
- [x] CHK003 - Is "history" defined record by record? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK004 - Is "restart" defined without implying a killed process or network activity? [Clarity, Spec §Assumptions, §Clarifications]
- [x] CHK005 - Is "contribution" defined so that "fabricated" can be decided per item? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the allowed history difference after reopening stated exactly? [Clarity, Spec §FR-003, §SC-002]

## Requirement Consistency

- [x] CHK007 - Are the mock-labelling rules consistent with earlier features (scripted results labelled mock)? [Consistency, Spec §FR-004]
- [x] CHK008 - Is the restart rule consistent with MG-357/359 (interrupted vs uncertain)? [Consistency, Spec §US2]

## Acceptance Criteria Quality

- [x] CHK009 - Are "0 missing, 0 duplicated, 0 mismatched" criteria measurable per view? [Measurability, Spec §SC-001]
- [x] CHK010 - Is "no provider request" measurable from durable records? [Measurability, Spec §SC-003, §FR-005]

## Scenario and Edge Case Coverage

- [x] CHK011 - Is the read-only reopen covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is a task with a recorded conflict required to be shown as staged, never approved? [Edge Case, Spec §Edge Cases]

## Non-Functional and Evidence

- [x] CHK013 - Is it stated that the GUI check uses a real on-disk workspace and the core check stays Qt-free? [Coverage, Spec §NFR-001]
- [x] CHK014 - Is it stated that the run says nothing about real model quality or usability (automation only)? [Assumption, Spec §Assumptions]
- [x] CHK015 - Is keyboard access in scope or explicitly delegated to the individual view features? [Gap]

## Dependencies

- [x] CHK016 - Are the dependencies on MG-454, MG-461 and MG-472..480 documented, with MG-467..471 as a divergence? [Dependency, plan.md]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. CHK015 is answered in tasks.md: keyboard
  operation is tested by each view's own panel test; the integration test reads the views.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; automated evidence only; owner-pending human checks labelled; divergences recorded in each feature's evidence
