# Run-Safety Requirements Checklist: "Run offline" really runs

**Purpose**: Unit tests for the requirements of MG-4603
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough. The writer left every box open.

## Requirement Completeness

- [x] CHK001 - Is the moment the run starts (right after the person's choice) stated? [Completeness, Spec §Clarifications] (reader T1R, 2026-12-24: right)
- [x] CHK002 - Is the offline work named (which engine, on which snapshot)? [Completeness, Spec §Clarifications] (reader T1R, 2026-12-24: right; the role on the native offline engine, on the task's base snapshot, task_launch.cpp:79-80 passes no provider)
- [x] CHK003 - Are all end states (candidate stored, failed with code, interrupted) covered? [Coverage, Spec §FR-001, §FR-004, §FR-005] (reader T1R, 2026-12-24: right, after the fix: FR-004 now says the interrupted task must not be refused for good; the launch step sets Running before the work, task_launch.cpp:104-106, and reopen recovers it only in Active or Paused sessions)

## Requirement Clarity

- [x] CHK004 - Is "never run twice" defined for done, in-progress and reopen cases? [Clarity, Spec §FR-003] (reader T1R, 2026-12-24: right)
- [x] CHK005 - Is "offered again" after a kill defined as the person's choice, never automatic? [Clarity, Spec §FR-004] (reader T1R, 2026-12-24: right, after the fix: one explicit action, never started by itself)

## Requirement Consistency

- [x] CHK006 - Do the requirements agree with the launch step's refusals and with MG-2518's scope? [Consistency, Spec §Facts] (reader T1R, 2026-12-24: right, after the fix: before it, the in-progress refusal, task_launch.cpp:64-66, contradicted "the person can run it again")
- [x] CHK007 - Is the panel text rule consistent with the owner gate on UI strings? [Consistency, Spec §FR-006] (reader T1R, 2026-12-24: right)
- [x] CHK008 - Does "nothing sent" agree with the offline profile's null provider? [Consistency, Spec §FR-002] (reader T1R, 2026-12-24: right; task_launch.cpp:79-80, and no dispatch mark is written without a provider, :107-111)

## Scenario Coverage

- [x] CHK009 - Are pause-only offers, read-only songs and double clicks covered? [Edge Case, Spec §Edge Cases] (reader T1R, 2026-12-24: right; tasks T006)
- [x] CHK010 - Is the kill before and after the candidate store covered separately? [Recovery, Spec §US1] (reader T1R, 2026-12-24: right; scenarios 3 and 4, tasks T004 and T005)

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-001 and SC-002 be measured in one offscreen test? [Measurability] (reader T1R, 2026-12-24: right)
- [x] CHK012 - Is the planted fault tied to one named test? [Measurability, Spec §SC-003] (reader T1R, 2026-12-24: right, after the fix: the spec's plant now matches the tasks' plant, the T009 connect removed, and each plant names its red test and log)

## Dependencies & Assumptions

- [x] CHK013 - Is the possible recovery change for interrupted tasks named, with its split rule? [Assumption, Plan §Complexity] (reader T1R, 2026-12-24: right; now a required task, T014, with the 3 h split rule)
- [x] CHK014 - Are the proposed sentences waiting for the owner written out in full? [Gap, Spec §Clarifications] (reader T1R, 2026-12-24: right; both written out)

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
