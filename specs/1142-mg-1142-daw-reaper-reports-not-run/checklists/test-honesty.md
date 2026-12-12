# Test-Honesty Checklist: MG-1142 DAW report checks report not_run without evidence

**Purpose**: Unit tests for the requirements of MG-1142 (skip vs pass, unchanged failing paths, driver and registration, portability, named tests)
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are the exact NOT RUN output lines specified for every skip situation of both checks? [Completeness, Spec §FR-001..003, contracts]
- [ ] CHK002 Is the exit code of every outcome (OK, FAILED, NOT RUN, usage) listed? [Completeness, data-model.md]
- [ ] CHK003 Are the driver and registration changes specified as separate requirements? [Completeness, Spec §FR-005, §FR-006]

## Requirement Clarity

- [ ] CHK004 Is "every Live run pending" defined in terms of compared runs and failures? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK005 Is "OK" restricted to "at least one run compared, no unexplained disagreement"? [Clarity, Spec §FR-004]
- [ ] CHK006 Is the meaning of a skip (never a pass, never cited as evidence) stated? [Clarity, Spec §Key Entities]

## Requirement Consistency

- [ ] CHK007 Are the single-run and root behaviours of the Ableton check consistent? [Consistency, Spec §US1 AS3, Clarifications]
- [ ] CHK008 Do the self-test expectations stated in FR-008 match the changed pending behaviour? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [ ] CHK009 Is each b81 acceptance id (D1-D5) traceable to a scenario or requirement? [Traceability, Spec §US1-3, §FR-007]
- [ ] CHK010 Are SC-001..SC-003 countable? [Measurability, Spec §SC]
- [ ] CHK011 Are the CTest names that prove each requirement named? [Traceability, Spec §FR-007, §FR-008, plan.md]

## Scenario and Edge Case Coverage

- [ ] CHK012 Is a mixed root (one pending, one compared run) addressed? [Edge Case, Spec §US2 AS3]
- [ ] CHK013 Is behaviour with `--write` on a missing or pending root specified? [Edge Case, Spec §Edge Cases, Assumptions]
- [ ] CHK014 Are all existing failing paths (disagreement, missing report, sha, stale record, no runs, newest REAPER below v2) required to keep failing? [Coverage, Spec §US2, §FR-004]

## Non-Functional and Dependencies

- [ ] CHK015 Is portability stated (no cmd or PowerShell; behaviour on CMake older than 3.29)? [Non-Functional, Spec §Edge Cases, plan.md]
- [ ] CHK016 Is the effect on the test-stamp wrapper and the batch parity check addressed? [Dependency, Spec §Edge Cases]
- [ ] CHK017 Is it stated that the skip code is opt-in so no other repository check changes? [Scope, plan.md Constraints]
- [ ] CHK018 Is the D5 dependency on the machine's evidence state handled without a false result? [Dependency, Spec §Clarifications, §FR-007]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
