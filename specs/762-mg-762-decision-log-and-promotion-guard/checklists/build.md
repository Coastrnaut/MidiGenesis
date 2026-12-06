# Build Requirements Quality Checklist: Decision log and promotion guard

**Purpose**: Validate that the MG-762 requirements for the decision log, its chain, replay and the promotion guard are complete, clear and testable before tasks and implementation
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/decision-log.md](../contracts/decision-log.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is complete.

## Requirement Completeness

- [x] CHK001 - Are all fields of a decision record listed? [Completeness, Spec §FR-002, Data model]
- [x] CHK002 - Are the moments when a record must be durable stated (provider request, stage write, run end)? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the chain rule stated, including the first record's previous hash? [Completeness, Spec §FR-003]
- [x] CHK004 - Is what replay compares against defined (draft branch and a fresh run)? [Completeness, Spec §FR-005]
- [x] CHK005 - Is the refusal code and its side effects (record, nothing changed) stated for the guard? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 - Is "no secret in the log" turned into a concrete rule (codes, hashes, check values only; no reply, prompt, transcript or credential)? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the per-record size limit quantified and reconciled with the 64 KiB clarification? [Clarity, Spec §FR-004, Clarifications Q2]
- [x] CHK008 - Is the storage location defined (workspace event records of the session)? [Clarity, Spec §Assumptions, Clarifications Q1]
- [x] CHK009 - Is verification's result defined (intact, or the first bad position)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK010 - Do the step kinds in the record match the MG-758 step kinds plus `promote`? [Consistency, Spec §FR-002, §FR-006]
- [x] CHK011 - Is the CLI promotion rule consistent with MG-767's scope (no promote flag)? [Consistency, Clarifications Q3]
- [x] CHK012 - Do the edge cases agree with FR-001 (refused runs write nothing)? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK013 - Is each acceptance outcome countable (100% runs, 3/3 planted changes, 1/1 refusal, 0 secrets)? [Measurability, Spec §SC-001..005]
- [x] CHK014 - Is "one record per step in order" checkable against the run's own step list? [Measurability, Spec §US1]

## Scenario and Edge Case Coverage

- [x] CHK015 - Is a run stopped part way covered (records 1..k intact)? [Coverage, Spec §US1 scenario 2]
- [x] CHK016 - Are edit, removal and reorder of records each covered? [Coverage, Spec §US2 scenario 2]
- [x] CHK017 - Are an oversize record, an empty log, several runs per session and a run that staged nothing covered? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is a kill between a stage write and its record addressed (detected by replay)? [Edge Case, Spec §Assumptions]

## Non-Functional, Dependencies and Assumptions

- [x] CHK019 - Are offline, 0 USD and Qt-free stated? [Non-Functional, Spec §FR-007]
- [x] CHK020 - Is reading the log side-effect free? [Non-Functional, Spec §FR-007]
- [x] CHK021 - Are the dependencies (MG-758 loop, workspace events, R6-025 promote) named? [Dependency, Plan §Technical Context]
- [x] CHK022 - Is the contract deliverable location named (round 6 contracts folder)? [Traceability, Plan §Project Structure]
- [x] CHK023 - Are evidence locations named? [Traceability, Quickstart]

## Appended 2026-12-06 (checklist run 2)

- [x] CHK024 - Is the behaviour defined when a record cannot be written for a reason other than size (store busy or read-only)? [Exception Flow, Spec §Edge Cases]
- [x] CHK025 - Is it stated that a run without a decision log behaves exactly as before (no records, same steps)? [Consistency, Spec §FR-001]

## Notes

- Review 2026-12-06: CHK001-CHK023 met as written. Run 2 appended CHK024 and CHK025; both needed a spec fix (edge case: any log write failure ends the run with that error and keeps earlier records; FR-001: no log given, no records and unchanged steps). 25/25 after the fix.
