# Client Checklist: Python studio client and experiment scaffold

**Purpose**: Unit tests for the requirements of MG-752 (preregistration integrity, offline/no-resend, transcript completeness, test isolation, naming mapping)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation is done.

## Preregistration Integrity

- [x] CHK001 Are all three freeze refusals (empty field, non-offline cost, fixture hash) specified with their exit code and named item? [Completeness, Spec §FR-008, US2-2]
- [x] CHK002 Is the 23-field form identified by its source document and is "filled" defined (non-empty value)? [Clarity, Spec §US2-1, FR-007]
- [x] CHK003 Is the post-freeze change refusal specified for each of the three locked files? [Coverage, Spec §US2-4, FR-009]
- [x] CHK004 Is it explicit that lint findings never refuse freeze or the runner? [Consistency, Spec §US2-3, Clarifications]
- [x] CHK005 Are the five lint rules named and is their scan scope (run.py and local imports) defined? [Clarity, Spec §Key Entities, Clarifications]

## Offline and No-Resend Rules

- [x] CHK006 Are the allowed provider forms limited (mock:, replay:) and is any other form refused? [Completeness, Spec §FR-005, Edge Cases]
- [x] CHK007 Is the zero-network, zero-spend rule stated? [Non-Functional, Spec §FR-012]
- [x] CHK008 Is it stated that a failed call is never retried or resent automatically? [Gap]

## Transcript Completeness

- [x] CHK009 Are the fields of a client call record listed? [Completeness, Spec §FR-006]
- [x] CHK010 Is the recording of rejected requests (no child started) specified? [Coverage, Spec §US1-2]
- [x] CHK011 Is "0 unrecorded calls" defined so it can be measured? [Measurability, Spec §US3-1, SC-004]

## Test Isolation

- [x] CHK012 Is it specified that tests write only to scratch roots, never to docs/lab/experiments? [Coverage, Clarifications]
- [x] CHK013 Is the behaviour without midigenesis_ws (skip line plus OK line) specified? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is the test form (cmake -P drivers, no new Python test file outside allowed places) stated? [Consistency, Spec §Assumptions]

## Naming Mapping and Scope

- [x] CHK015 Is every plan-entry file name mapped to its place in the current tree? [Completeness, Spec §Naming note]
- [x] CHK016 Is the dependency on MG-740 for replay and the pipelined stop after analyze stated? [Dependency, Spec §Assumptions]
- [x] CHK017 Is the weight of the two acceptance tests (verification, never claim support) stated? [Clarity, Spec §Edge Cases]
- [x] CHK018 Is there an anchored ctest line naming all eight tests? [Measurability, Spec §SC-006]

## Notes

- Review 2026-12-06: CHK008 (no resend) and CHK011 (unrecorded call undefined) failed first; fixed by FR-013 and a definition in US3-1. 18/18 met.
- `/speckit-implement` reads checklist state but does not modify markers.
