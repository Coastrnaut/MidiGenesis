# Stop order checklist: the unsaved stop with several jobs (MG-4562)

**Purpose**: unit tests for the requirements of when the unsaved stop takes effect
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 - Is the moment the stop takes effect named relative to the store, the after-send read and the record? [Completeness, Spec §FR-001, contracts]
- [ ] CHK002 - Are all files covered whose loss triggers the stop? [Completeness, Spec §FR-007]
- [ ] CHK003 - Is what happens to the held cell's receipt (settled or not) stated? [Completeness, Spec §FR-007, Clarifications]
- [ ] CHK004 - Are the code and exit code named, and the same as MG-3930's? [Consistency, Spec §FR-001, Key Entities]

## Requirement Clarity

- [ ] CHK005 - Is "under way" defined so a reviewer can tell a going send from a new one? [Clarity, Spec §FR-002, FR-003, Clarifications]
- [ ] CHK006 - Is "slow" in the test input given as a number? [Measurability, Spec §User paths, Clarifications]

## Requirement Consistency

- [ ] CHK007 - Do the priority rules for other stop codes agree with MG-3930 FR-003? [Consistency, Spec §FR-005, Edge Cases]
- [ ] CHK008 - Is the one-job case required to stay as today, apart from the event's earlier place? [Consistency, Spec §FR-006]

## Scenario and Edge Case Coverage

- [ ] CHK009 - Are the cases "record not writable", "spend stop at the same time" and "pause by another worker" covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Is a kill during the slow read covered, with nothing resent? [Recovery, Spec §User paths]
- [ ] CHK011 - Is the interleaved plan covered? [Coverage, Spec §Edge Cases]

## User paths (B13.6)

- [ ] CHK012 - Does a user path run the real binary, with the core test named as an inner check only? [Traceability, Spec §User paths]
- [ ] CHK013 - Does the INPUT of each path show the fault (two jobs and a slow read), with a NOT control? [Coverage, Spec §User paths]
- [ ] CHK014 - Does each FR and SC name its test and where it runs? [Traceability, Spec §Tests and planted faults]
- [ ] CHK015 - Is the test-only delay kept out of the product's options? [Constraint, Spec §Clarifications, Plan §Technical Context]

## Dependencies and promise texts

- [ ] CHK016 - Is it stated that MG-3930 (passed) is not edited, and how its FR-003 is met? [Dependency, Spec §Assumptions]
- [ ] CHK017 - Are promise texts for converge listed with their test? [Traceability, Spec §Assumptions]
- [ ] CHK018 - Which public page names this behaviour, and does it change with this feature? [Gap]

## Notes

- `/speckit-implement` reads these markers and does not change them.
