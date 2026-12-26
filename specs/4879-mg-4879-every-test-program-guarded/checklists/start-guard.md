# Start Guard Checklist: Every test program is guarded when it is started by hand

**Purpose**: Check that the requirements say completely and clearly that a test program cannot reach real keys, records, model programs or
outside addresses, and when a paid path opens
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This custom checklist is reviewer-owned. `[x]` means the reviewer judged that the requirement text meets the
criterion; it does not mean the code is done. The builder leaves every box open for an outside judge.

## Requirement Completeness

- [ ] CHK001 - Are all four protected things (key store, key-ring record, model programs, outside addresses) covered for every test program? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 - Is it defined which programs count as test programs, and what is not promised for the others? [Completeness, Spec §Clarifications, §Assumptions]
- [ ] CHK003 - Are both paid paths named, with everything that is needed to open each? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 - Is the result stated for every kind of value (absent, empty, `1`, `0`, not understood), inside and outside the runners? [Clarity, Spec §FR-001, §FR-003, §FR-004]
- [ ] CHK005 - Is "before its own work begins" clear about when the guard acts? [Clarity, Spec §FR-001, §FR-009]
- [ ] CHK006 - Is it clear what `hybrid_run` may and may not reach? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK007 - Is the change against MG-4742's rule for `0` stated, so that both features can be read together? [Consistency, Spec §Clarifications, §FR-004]
- [ ] CHK008 - Do the user stories and requirements agree that only a named paid path opens the guard? [Consistency, Spec §US2, §FR-003 to §FR-005]

## Acceptance Criteria Quality

- [ ] CHK009 - Can each success criterion be decided by a count or a pass/fail result? [Measurability, Spec §SC-001 to §SC-006]
- [ ] CHK010 - Is it required that a program without the guard is found without being started? [Measurability, Spec §FR-007]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are programs that were not built, or are left out on purpose, addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is it addressed that the report setting may be left behind in a shell? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is it stated how a planted fault is shown without risk to real keys or money? [Coverage, Spec §SC-006]

## Dependencies & Assumptions

- [ ] CHK014 - Are the limits named: scripts, developer tools, and the ten tests of MG-4831? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
