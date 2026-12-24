# Money and stop rules checklist: the factory's usage headroom (MG-4573)

**Purpose**: unit tests for the requirements of the headroom refusal (money, stop, wording, user paths)
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 - Is the limit for each window (five-hour, weekly) named with its source (arm field, owner decision)? [Completeness, Spec §FR-001, Assumptions]
- [ ] CHK002 - Is the estimate defined for each window separately, with what counts as one song's use? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the behaviour before any settled song defined, with and without the arm's planned figure? [Completeness, Spec §FR-002, US2-2]
- [ ] CHK004 - Are the halt codes, run states and exit codes all named? [Completeness, Spec §FR-003, contracts]
- [ ] CHK005 - Are all three places where the person reads the reason named? [Completeness, Spec §FR-004, SC-003]

## Requirement Clarity

- [ ] CHK006 - Is "reaches the limit" exact (at or above) and the same for both windows? [Clarity, Spec §FR-001]
- [ ] CHK007 - Is "started, unsettled sends" defined so a reviewer can count them with 2+ jobs? [Clarity, Spec §FR-001, Edge Cases]
- [ ] CHK008 - Is the message text given word for word, with each figure's place? [Clarity, Spec §US2-1, contracts]

## Requirement Consistency

- [ ] CHK009 - Do the pause/stop choices agree with today's five-hour pause and weekly stop (MG-3910, decision 341)? [Consistency, Spec §FR-003]
- [ ] CHK010 - Does the no-override rule agree with the consent rules (a new plan, a new consent)? [Consistency, Spec §FR-008, Clarifications]
- [ ] CHK011 - Does the new arm field's place in the plan hash agree with the consent staleness rule? [Consistency, Plan §Constitution Check]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are unsettled, zero and negative uses (a reset between before and after) covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Are rerun, interleave and typed-in readings covered by the same rule? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is the kill-and-rerun case written so nothing refused is sent by itself? [Recovery, Spec §FR-005, User paths]
- [ ] CHK015 - Is "unchanged below the limit" measurable (records, events, sends)? [Measurability, Spec §FR-006, SC-002]

## User paths (B13.6)

- [ ] CHK016 - Does each user path name a real entry point (the binary, or the Run page offscreen), not an inner function? [Traceability, Spec §User paths]
- [ ] CHK017 - Does each path give INPUT that would show the fault, and a NOT control? [Coverage, Spec §User paths]
- [ ] CHK018 - Does each FR and SC name its test and where it runs (gate, CI docs)? [Traceability, Spec §Tests and planted faults]
- [ ] CHK019 - Is the window path's dependency on the offscreen runner (MG-4572) stated? [Dependency, Spec §User paths]

## Dependencies and promise texts

- [ ] CHK020 - Are the neighbouring ids of part F named, with what this feature leaves to them? [Dependency, Spec §Assumptions]
- [ ] CHK021 - Is each promise text listed for converge with its test? [Traceability, Spec §Assumptions, FR-007]
- [ ] CHK022 - Which public page names this behaviour, and does it change with this feature? [Gap]

## Notes

- `/speckit-implement` reads these markers and does not change them.
