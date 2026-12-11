# Test-Safety Checklist: MG-1197 RUN_SERIAL GUI and big serial tests to RESOURCE_LOCK

**Purpose**: Unit tests for the requirements on coverage preservation, lock reasons, proof runs and out-of-scope serial tests
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item, not that the work is done.

## Requirement Completeness

- [ ] CHK001 - Is the exact set of tests to convert named in a file rather than described by pattern? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the shared resource that the qt-offscreen lock protects named concretely (store, folders)? [Completeness, Spec §Background]
- [ ] CHK003 - Is a decision with a written reason given for each of the three big serial tests? [Completeness, Spec §FR-005, Decision table]
- [ ] CHK004 - Are the serial tests left out of scope listed with their reasons? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 - Is "no coverage loss" defined as an identical registered name list? [Clarity, Spec §FR-003, SC-004]
- [ ] CHK006 - Is "serial wall" defined with its data source and formula? [Clarity, Spec §Key Entities, Clarifications]
- [ ] CHK007 - Is the neighbour set defined precisely enough to reproduce? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK008 - Is the converted count (98) consistent between FR-001, SC-001 (172 -> 74) and the list file? [Consistency]
- [ ] CHK009 - Do the move-2 decisions agree with the plan rule that real process-tree kill timing stays serial? [Consistency, Spec §Decision table]

## Acceptance Criteria Quality

- [ ] CHK010 - Are the proof runs specified with repetition count, job count and pool? [Measurability, Spec §FR-006]
- [ ] CHK011 - Are before/after measurements required to be stored in the spec folder? [Measurability, Spec §FR-008]

## Edge Case and Exception Coverage

- [ ] CHK012 - Is the handling of a converted test that fails only under parallel load specified, without retries or longer timeouts? [Exception Flow, Spec §Edge Cases, Clarifications]
- [ ] CHK013 - Is the interaction with locks appended by governance.temp_leak addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional and Constraints

- [ ] CHK014 - Is "Windows outputs unchanged" tied to a concrete rule (no product source change)? [Constraint, Spec §FR-004]
- [ ] CHK015 - Is each change required to carry its reason beside the CMake registration? [Traceability, Spec §FR-002]

## Dependencies & Assumptions

- [ ] CHK016 - Is the assumption that non-GUI parallel tests do not use the studio runner's settings store stated? [Assumption, Spec §Assumptions]
- [ ] CHK017 - Are the predecessors (MG-1014, MG-1087) and the follow-ups (MG-1198, MG-1200) named? [Dependency, Spec §Input, Decision table]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
