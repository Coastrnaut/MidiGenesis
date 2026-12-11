# Test-Safety Checklist: MG-1199 temp_leak first-run per-test check

**Purpose**: Unit tests for the requirements on leak-check coverage, planted cases, filtered runs, the extended-tier move of research.r6_e51 and unchanged timeouts/retries
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item, not that the work is done.

## Requirement Completeness

- [ ] CHK001 - Are the 17 default subjects and the 1 extended subject named individually rather than as "today's list minus one"? [Completeness, Spec §FR-007]
- [ ] CHK002 - Is "leftover" defined, including the one entry that is deliberately not counted? [Completeness, Spec §Background]
- [ ] CHK003 - Is the source used to decide that a subject ran in this invocation named? [Completeness, Spec §FR-003, Clarifications]
- [ ] CHK004 - Are all three planted cases (leaked file, leaked child process, clean subject) required, with the expected verdict of each? [Completeness, Spec §FR-009, US2]
- [ ] CHK005 - Is the tier disposition (audit row) for the new extended-tier check required? [Gap, Spec §FR-008]

## Requirement Clarity

- [ ] CHK006 - Is the re-run path defined as identical to the current check (folder, command, environment, timeout, pass expression)? [Clarity, Spec §FR-004]
- [ ] CHK007 - Is the content of a failure message (subject and relative path) specified? [Clarity, Spec §FR-005, US1]
- [ ] CHK008 - Is the handling of a subject that already sets its own TEMP stated? [Clarity, Spec §Edge Cases, FR-001]

## Requirement Consistency

- [ ] CHK009 - Is the ordering rule (DEPENDS, no pulling) consistent between FR-003, the edge cases and User Story 3? [Consistency]
- [ ] CHK010 - Do SC-006's added tests match the contract's registrations (extended check and self-test only)? [Consistency, Spec §SC-006]

## Acceptance Criteria Quality

- [ ] CHK011 - Is the time target tied to a recorded source (gate manifest) rather than an estimate? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is the old = new proof defined per subject on the same commit? [Measurability, Spec §FR-010, SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are filtered runs covered both ways (subject alone; check alone)? [Coverage, Spec §US3, Edge Cases]
- [ ] CHK014 - Is a subject that fails on its first run covered without a retry? [Exception Flow, Spec §FR-006]
- [ ] CHK015 - Is the gate's rerun-once (until-pass:2) interaction with the check addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is the case of a CTest whose running log is missing or unreadable covered with a non-vacuous fallback? [Exception Flow, Spec §Assumptions]

## Non-Functional and Constraints

- [ ] CHK017 - Are "no timeout lowered, no retry added, no assertion changed" stated as requirements? [Constraint, Spec §FR-013]
- [ ] CHK018 - Is the rule that the self-test stops only the processes it started stated? [Constraint, Spec §FR-009]
- [ ] CHK019 - Are the kept RESOURCE_LOCKs, MG_KEEP_TEMP and MG_LEDGER_GIT_CACHE behaviours required? [Constraint, Spec §FR-011, FR-012]

## Dependencies and Assumptions

- [ ] CHK020 - Are the dependencies on MG-1034's reset fixture, MG-1014/1087's tiers and MG-1197's landing stated, with the files kept disjoint from MG-1198? [Dependency, Spec §Assumptions]

## Notes

- Evaluated by the lead's reviewer agent after generation; `/speckit-implement` reads the markers but does not change them.
