# Test Safety Checklist: MG-1198 RUN_SERIAL parallel-safe part b

**Purpose**: Unit tests for the requirements of MG-1198: coverage not lost, locks name real resources, kept-serial reasons, proof evidence named, no product change
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [ ] CHK001 Does the spec list every RUN_SERIAL test of the in-scope folders (governance, evidence, r6 process, ledger tests, repo_check batches) with a decision? [Completeness, Spec §Background]
- [ ] CHK002 Is the shared resource named for every converted test that takes a lock? [Completeness, Spec §Background]
- [ ] CHK003 Is a reason stated for each converted test that takes no lock? [Completeness, Spec §FR-001]
- [ ] CHK004 Is the written reason for each kept-serial test specified, and where it is written? [Completeness, Spec §FR-005, §US3]
- [ ] CHK005 Are the evidence files of the proof named? [Completeness, Spec §FR-006, §FR-008]
- [ ] CHK006 Is the registration bookkeeping a new governance test needs (dispositions row) required? [Gap]

## Requirement Clarity

- [ ] CHK007 Is the count of converted tests stated consistently (registrations vs tests)? [Clarity, Spec §FR-001, §SC-001]
- [ ] CHK008 Is the neighbour set defined precisely enough to reproduce? [Clarity, Spec §Clarifications]
- [ ] CHK009 Is "serial wall" defined with its data source and its estimate status? [Clarity, Spec §FR-008, §Assumptions]
- [ ] CHK010 Is the check's pass/fail rule stated, including that going back to RUN_SERIAL is allowed? [Clarity, Spec §FR-007, §US2]

## Requirement Consistency

- [ ] CHK011 Do the decision table, FR-001 and the edge cases agree on which tests are touched and which are out of scope? [Consistency]
- [ ] CHK012 Does the proof-failure rule (FR-009) agree with the no-retry/no-timeout constraint and the clarification? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK013 Are SC-001..SC-004 each measurable from named artefacts? [Measurability, Spec §SC]
- [ ] CHK014 Is "test list identical" defined by name, with the one added check stated? [Measurability, Spec §FR-003, contract]

## Scenario and Edge Case Coverage

- [ ] CHK015 Are tests absent on some platforms or configurations (Qt, Python guards) addressed by the check? [Edge Case, Gap]
- [ ] CHK016 Is the interaction with governance.temp_leak's appended locks addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 Is a planted failure required so a missing lock cannot pass silently? [Coverage, Spec §FR-007]

## Non-Functional, Dependencies and Boundaries

- [ ] CHK018 Is "no product change, Windows outputs byte-identical" stated? [Non-Functional, Spec §FR-004]
- [ ] CHK019 Are files owned by another running agent (MG-1199/1200) excluded explicitly? [Dependency, Spec §Edge Cases]
- [ ] CHK020 Is the dependency on MG-1197's qt-offscreen lock stated? [Assumption, Spec §Assumptions]
