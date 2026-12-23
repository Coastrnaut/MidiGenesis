# Fault-Safety Requirements Checklist: Storage faults during saves (MG-2459)

**Purpose**: Unit tests for the requirements of MG-2459 (safe version, retry and export, lock and writer queue, recovery
copy, paths, termination mid-save, planted controls, offline)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the version the status must name after a failure defined as the last committed version (not the failed change)? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the outcomes of a retry while the fault is still active specified? [Completeness, Spec §Edge Cases]
- [x] CHK003 - Is "export" defined precisely enough to be checked (what is written, where, how it is compared)? [Clarity, Spec §Clarifications]
- [x] CHK004 - Are both lock and writer-queue properties stated (refusal of a second writer; one-at-a-time, in order)? [Completeness, Spec §FR-003]
- [x] CHK005 - Is the recovery copy required to hold the notes themselves, with the compared note fields named? [Completeness, Spec §US2]

## Requirement Clarity

- [x] CHK006 - Is "raw path" defined with concrete patterns rather than left to judgement? [Clarity, Spec §Clarifications]
- [x] CHK007 - Are all person-facing texts in scope listed (message, action, header text, tooltip, accessible name)? [Clarity, Spec §FR-005]
- [x] CHK008 - Is "unresolved" on reopen defined by observable records (scan condition, draft, save status)? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is the termination point of the child ("inside the commit, after the draft checkpoint") stated unambiguously? [Clarity, Spec §US3]

## Requirement Consistency

- [x] CHK010 - Are the paused-billing and never-saved rules consistent between FR-001, FR-007 and the US1 scenarios? [Consistency]
- [x] CHK011 - Does the edge case "termination before any draft" agree with FR-006 (no invented change)? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Is each success criterion countable (4 of 4, 100% of notes, 0 paths, 1 of 1)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK013 - Is each acceptance test named and mapped to its stories (ac01 → US1, ac02 → US2, ac03 → US3)? [Traceability]
- [x] CHK014 - Is the planted control for each test stated so a reverted residual must fail it? [Completeness, Spec §FR-009]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are all six fault kinds covered by the no-path requirement, including store messages that carry a path? [Coverage, Spec §US2]
- [x] CHK016 - Is the recovery (post-fault) flow covered: retry stores exactly once, then export? [Coverage, Spec §US1]
- [x] CHK017 - Is a second writer during a failing save covered? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK018 - Are offline / no-provider / no-spend constraints stated? [Assumption, Spec §Assumptions]
- [x] CHK019 - Is the rule "no real disk filled or damaged; temp folders and the existing oracle only" stated? [Assumption, Spec §Assumptions]
- [x] CHK020 - Is byte-identity of goldens, fixtures and schema required? [Completeness, Spec §FR-008]
- [x] CHK021 - Is MG-350 named as the only predecessor? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
