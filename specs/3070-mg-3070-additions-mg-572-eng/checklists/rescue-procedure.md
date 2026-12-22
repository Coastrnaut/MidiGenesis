# Rescue Procedure Requirements Quality Checklist: MG-3070

**Purpose**: Unit tests for the requirements of the end-to-end restore procedure run
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all six procedure steps listed in the order the guide gives them? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the documented outcome of each step stated as a requirement? [Completeness, Spec §FR-002..FR-007]
- [ ] CHK003 - Is the refusal of an altered backup included, not only the successful restore? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is the effect of library forget on song folders stated? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 - Is the damage applied to the song defined precisely enough to repeat? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "keep the folder" defined as a byte-level comparison of every file? [Clarity, Spec §FR-003]
- [ ] CHK007 - Are both accepted outcomes of the rescue export defined, with what makes each acceptable? [Clarity, Spec §FR-004]
- [ ] CHK008 - Is "the restored copy is listed" defined for both a found and an ambiguous resolve? [Clarity, Spec §Clarifications]
- [ ] CHK009 - Is the exit status of the check step given as a number? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK010 - Do US1 scenario 6, FR-007 and SC-004 agree on what the library must do? [Consistency]
- [ ] CHK011 - Do the edge cases and the clarification agree on the kind of damage? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 - Are SC-001..SC-004 countable and objectively checkable? [Measurability, Spec §SC]
- [ ] CHK013 - Does SC-004 name one planted fault for each step that could go wrong? [Coverage, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Is an unreadable damaged folder addressed (in or out of scope, with a reason)? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is drift between the guide text and the run addressed? [Coverage, Spec §FR-008]
- [ ] CHK016 - Are studio-only steps scoped out with the tests that cover them named? [Coverage, Spec §Assumptions]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK017 - Are offline, no-provider and no-product-change constraints stated? [Non-Functional, Spec §FR-009]
- [ ] CHK018 - Is the boundary of files the run may read or write stated? [Non-Functional, Spec §Clarifications]
- [ ] CHK019 - Are the predecessor and the commands the run depends on named? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist's state but does not change its markers.
