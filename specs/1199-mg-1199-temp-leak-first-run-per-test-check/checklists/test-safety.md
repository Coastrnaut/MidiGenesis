# Test-Safety Checklist: MG-1199 temp_leak first-run per-test check

**Purpose**: Unit tests for the requirements on leak-check coverage, planted cases, filtered runs, the extended-tier move of research.r6_e51 and unchanged timeouts/retries
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item, not that the work is done.

## Requirement Completeness

- [x] CHK001 - Are the 17 default subjects and the 1 extended subject named individually rather than as "today's list minus one"? [Completeness, Spec §FR-007]
- [x] CHK002 - Is "leftover" defined, including the one entry that is deliberately not counted? [Completeness, Spec §Background]
- [x] CHK003 - Is the source used to decide that a subject ran in this invocation named? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK004 - Are all three planted cases (leaked file, leaked child process, clean subject) required, with the expected verdict of each? [Completeness, Spec §FR-009, US2]
- [x] CHK005 - Is the tier disposition (audit row) for the new extended-tier check required? [Gap, Spec §FR-008]

## Requirement Clarity

- [x] CHK006 - Is the re-run path defined as identical to the current check (folder, command, environment, timeout, pass expression)? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the content of a failure message (subject and relative path) specified? [Clarity, Spec §FR-005, US1]
- [x] CHK008 - Is the handling of a subject that already sets its own TEMP stated? [Clarity, Spec §Edge Cases, FR-001]

## Requirement Consistency

- [x] CHK009 - Is the ordering rule (DEPENDS, no pulling) consistent between FR-003, the edge cases and User Story 3? [Consistency]
- [x] CHK010 - Do SC-006's added tests match the contract's registrations (extended check and self-test only)? [Consistency, Spec §SC-006]

## Acceptance Criteria Quality

- [x] CHK011 - Is the time target tied to a recorded source (gate manifest) rather than an estimate? [Measurability, Spec §SC-001]
- [x] CHK012 - Is the old = new proof defined per subject on the same commit? [Measurability, Spec §FR-010, SC-005]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are filtered runs covered both ways (subject alone; check alone)? [Coverage, Spec §US3, Edge Cases]
- [x] CHK014 - Is a subject that fails on its first run covered without a retry? [Exception Flow, Spec §FR-006]
- [x] CHK015 - Is the gate's rerun-once (until-pass:2) interaction with the check addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the case of a CTest whose running log is missing or unreadable covered with a non-vacuous fallback? [Exception Flow, Spec §Assumptions]

## Non-Functional and Constraints

- [x] CHK017 - Are "no timeout lowered, no retry added, no assertion changed" stated as requirements? [Constraint, Spec §FR-013]
- [x] CHK018 - Is the rule that the self-test stops only the processes it started stated? [Constraint, Spec §FR-009]
- [x] CHK019 - Are the kept RESOURCE_LOCKs, MG_KEEP_TEMP and MG_LEDGER_GIT_CACHE behaviours required? [Constraint, Spec §FR-011, FR-012]

## Dependencies and Assumptions

- [x] CHK020 - Are the dependencies on MG-1034's reset fixture, MG-1014/1087's tiers and MG-1197's landing stated, with the files kept disjoint from MG-1198? [Dependency, Spec §Assumptions]

## Build engineer review (2026-12-10)

- [x] CHK021 - Is the "ran" signal defined per test and per run (stamp path, contents, writer) instead of a shared log? [Completeness, Spec §FR-001, FR-003, Clarifications]
- [x] CHK022 - Is "stale stamp" defined against a named marker, and is a stale, missing or incomplete stamp required to cause a re-run? [Clarity, Spec §FR-002, FR-003]
- [x] CHK023 - Are exact exit-code pass-through (SKIP_RETURN_CODE, WILL_FAIL), repeat-until-pass and concurrent invocations on one build tree addressed? [Edge Case, Spec §Edge Cases, Assumptions]

## Notes

- Evaluated by the lead's reviewer agent after generation; `/speckit-implement` reads the markers but does not change them.
