# Client Checklist: Python studio client and experiment scaffold

**Purpose**: Unit tests for the requirements of MG-752 (preregistration integrity, offline/no-resend, transcript completeness, test isolation, naming mapping)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation is done.

## Preregistration Integrity

- [ ] CHK001 Are all three freeze refusals (empty field, non-offline cost, fixture hash) specified with their exit code and named item? [Completeness, Spec §FR-008, US2-2]
- [ ] CHK002 Is the 23-field form identified by its source document and is "filled" defined (non-empty value)? [Clarity, Spec §US2-1, FR-007]
- [ ] CHK003 Is the post-freeze change refusal specified for each of the three locked files? [Coverage, Spec §US2-4, FR-009]
- [ ] CHK004 Is it explicit that lint findings never refuse freeze or the runner? [Consistency, Spec §US2-3, Clarifications]
- [ ] CHK005 Are the five lint rules named and is their scan scope (run.py and local imports) defined? [Clarity, Spec §Key Entities, Clarifications]

## Offline and No-Resend Rules

- [ ] CHK006 Are the allowed provider forms limited (mock:, replay:) and is any other form refused? [Completeness, Spec §FR-005, Edge Cases]
- [ ] CHK007 Is the zero-network, zero-spend rule stated? [Non-Functional, Spec §FR-012]
- [ ] CHK008 Is it stated that a failed call is never retried or resent automatically? [Gap]

## Transcript Completeness

- [ ] CHK009 Are the fields of a client call record listed? [Completeness, Spec §FR-006]
- [ ] CHK010 Is the recording of rejected requests (no child started) specified? [Coverage, Spec §US1-2]
- [ ] CHK011 Is "0 unrecorded calls" defined so it can be measured? [Measurability, Spec §US3-1, SC-004]

## Test Isolation

- [ ] CHK012 Is it specified that tests write only to scratch roots, never to docs/lab/experiments? [Coverage, Clarifications]
- [ ] CHK013 Is the behaviour without midigenesis_ws (skip line plus OK line) specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is the test form (cmake -P drivers, no new Python test file outside allowed places) stated? [Consistency, Spec §Assumptions]

## Naming Mapping and Scope

- [ ] CHK015 Is every plan-entry file name mapped to its place in the current tree? [Completeness, Spec §Naming note]
- [ ] CHK016 Is the dependency on MG-740 for replay and the pipelined stop after analyze stated? [Dependency, Spec §Assumptions]
- [ ] CHK017 Is the weight of the two acceptance tests (verification, never claim support) stated? [Clarity, Spec §Edge Cases]
- [ ] CHK018 Is there an anchored ctest line naming all eight tests? [Measurability, Spec §SC-006]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
