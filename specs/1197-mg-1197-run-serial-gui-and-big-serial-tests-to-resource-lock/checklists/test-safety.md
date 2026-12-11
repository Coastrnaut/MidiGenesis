# Test-Safety Checklist: MG-1197 RUN_SERIAL GUI and big serial tests to RESOURCE_LOCK

**Purpose**: Unit tests for the requirements on coverage preservation, lock reasons, proof runs and out-of-scope serial tests
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item, not that the work is done.

## Requirement Completeness

- [x] CHK001 - Is the exact set of tests to convert named in a file rather than described by pattern? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the shared resource that the qt-offscreen lock protects named concretely (store, folders)? [Completeness, Spec §Background]
- [x] CHK003 - Is a decision with a written reason given for each of the three big serial tests? [Completeness, Spec §FR-005, Decision table]
- [x] CHK004 - Are the serial tests left out of scope listed with their reasons? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "no coverage loss" defined as an identical registered name list? [Clarity, Spec §FR-003, SC-004]
- [x] CHK006 - Is "serial wall" defined with its data source and formula? [Clarity, Spec §Key Entities, Clarifications]
- [x] CHK007 - Is the neighbour set defined precisely enough to reproduce? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the converted count (93) consistent between FR-001, SC-001 (172 -> 79) and the list file? [Consistency]
- [x] CHK009 - Do the move-2 decisions agree with the plan rule that real process-tree kill timing stays serial? [Consistency, Spec §Decision table]

## Acceptance Criteria Quality

- [x] CHK010 - Are the proof runs specified with repetition count, job count and pool? [Measurability, Spec §FR-006]
- [x] CHK011 - Are before/after measurements required to be stored in the spec folder? [Measurability, Spec §FR-008]

## Edge Case and Exception Coverage

- [x] CHK012 - Is the handling of a converted test that fails only under parallel load specified, without retries or longer timeouts? [Exception Flow, Spec §Edge Cases, Clarifications]
- [x] CHK013 - Is the interaction with locks appended by governance.temp_leak addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional and Constraints

- [x] CHK014 - Is "Windows outputs unchanged" tied to a concrete rule (no product source change)? [Constraint, Spec §FR-004]
- [x] CHK015 - Is each change required to carry its reason beside the CMake registration? [Traceability, Spec §FR-002]

## Dependencies & Assumptions

- [x] CHK016 - Is the assumption that non-GUI parallel tests do not use the studio runner's settings store stated? [Assumption, Spec §Assumptions]
- [x] CHK017 - Are the predecessors (MG-1014, MG-1087) and the follow-ups (MG-1198, MG-1200) named? [Dependency, Spec §Input, Decision table]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
