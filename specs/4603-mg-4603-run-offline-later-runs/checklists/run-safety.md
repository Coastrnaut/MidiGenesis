# Run-Safety Requirements Checklist: "Run offline" really runs

**Purpose**: Unit tests for the requirements of MG-4603
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [ ] CHK001 - Is the moment the run starts (right after the person's choice) stated? [Completeness, Spec §Clarifications]
- [ ] CHK002 - Is the offline work named (which engine, on which snapshot)? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Are all end states (candidate stored, failed with code, interrupted) covered? [Coverage, Spec §FR-001, §FR-004, §FR-005]

## Requirement Clarity

- [ ] CHK004 - Is "never run twice" defined for done, in-progress and reopen cases? [Clarity, Spec §FR-003]
- [ ] CHK005 - Is "offered again" after a kill defined as the person's choice, never automatic? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK006 - Do the requirements agree with the launch step's refusals and with MG-2518's scope? [Consistency, Spec §Facts]
- [ ] CHK007 - Is the panel text rule consistent with the owner gate on UI strings? [Consistency, Spec §FR-006]
- [ ] CHK008 - Does "nothing sent" agree with the offline profile's null provider? [Consistency, Spec §FR-002]

## Scenario Coverage

- [ ] CHK009 - Are pause-only offers, read-only songs and double clicks covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Is the kill before and after the candidate store covered separately? [Recovery, Spec §US1]

## Acceptance Criteria Quality

- [ ] CHK011 - Can SC-001 and SC-002 be measured in one offscreen test? [Measurability]
- [ ] CHK012 - Is the planted fault tied to one named test? [Measurability, Spec §SC-003]

## Dependencies & Assumptions

- [ ] CHK013 - Is the possible recovery change for interrupted tasks named, with its split rule? [Assumption, Plan §Complexity]
- [ ] CHK014 - Are the proposed sentences waiting for the owner written out in full? [Gap, Spec §Clarifications]

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
