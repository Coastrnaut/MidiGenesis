# Equivalence Checklist: MG-3696 slice 1 (row helpers behind the review server)

**Purpose**: Check that the requirements for moving the row helpers fully define byte identity, Python semantics, error parity, key order, the kept-in-Python list and the Music guard.
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ticking an item (`[x]`) means the reviewer has judged that the requirement text meets that criterion. It does not mean
the implementation is done. /speckit-implement reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Does the spec name every helper that moves, and every helper that stays, with no name left unassigned? [Completeness, Spec §FR-001, §FR-008]
- [x] CHK002 - Is the return type the old code gave each helper (set, tuple, list or dict) stated? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the error kinds to reproduce (require messages, missing keys) and the ones not reproduced stated? [Completeness, Spec §FR-003, Edge Cases]
- [x] CHK004 - Is the server-missing or server-stopped behaviour defined, including that there is no fallback to the old Python? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "byte-identical" defined: what bytes are compared, and how sets and exceptions are represented in the comparison? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK006 - Are the time fields excluded from the run comparison listed by name? [Clarity, Spec §FR-006]
- [x] CHK007 - Are Python equality, truth and identity rules spelled out with examples (1 == 1.0 == true, `is True`)? [Clarity, Spec §Edge Cases]
- [x] CHK008 - Is the integer-versus-float result rule stated? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK009 - Is the key-order requirement consistent with how copied sub-objects (delta) are written? [Consistency, Spec §Edge Cases, Plan §Design decisions]
- [x] CHK010 - Is the kept-in-Python table consistent with the slice split (MG-3697..3699)? [Consistency, Spec §Kept in Python]
- [x] CHK011 - Do FR-004 (routes keeps the caller's objects) and the contract (routes answers indices) agree? [Consistency, Contract]

## Acceptance Criteria Quality

- [x] CHK012 - Can SC-001..SC-005 each be checked objectively (a count, a zero-edit diff, digests)? [Measurability, Spec §SC]
- [x] CHK013 - Is the recorded fixture tied to a named base revision, so that "old" is reproducible? [Traceability, Spec §Assumptions, Clarifications]

## Scenario and Edge Coverage

- [x] CHK014 - Are the error-path cases (bad ids, duplicate ids, bad rounds, bad groups, inconsistent progress) in scope of the planted cases? [Coverage, Spec §US1 AS1]
- [x] CHK015 - Are alias rows (conditions, group_results) and pending, failed or invalid priors covered? [Coverage, Spec §FR-001]
- [x] CHK016 - Is the case of rows with tied sort keys (equal deltas) addressed by the stable-order requirement? [Edge Case, Spec §FR-007]

## Non-Functional

- [x] CHK017 - Is the cost per call bounded (one pipe round trip; conditions sends only the rows it reads)? [Performance, Plan §Technical Context]
- [x] CHK018 - Are the Qt-free rule and the std::stable_sort rule stated as requirements? [Constraint, Spec §FR-007]

## Dependencies, Assumptions and the Music Guard

- [x] CHK019 - Is the dependency on review-serve being started once per process (MG-3618) stated as an assumption? [Assumption, Spec §Assumptions]
- [x] CHK020 - Is the no-Music-number-moves guard tied to a checkable outcome (the planted run of SC-003)? [Measurability, Spec §SC-005]

## Notes

- Reviewer-owned. Tick an item only when the requirement text meets it.
