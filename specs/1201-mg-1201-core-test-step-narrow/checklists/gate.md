# Gate Tooling Requirements Checklist: MG-1201

**Purpose**: Unit tests for the requirements of the narrowed core test step (clarity, consistency, failure paths,
unchanged guards, evidence)
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is done.

## Requirement Clarity

- [ ] CHK001 - Is the core filter given as one exact pattern with its single defining location? [Clarity, Spec §FR-001, data-model.md]
- [ ] CHK002 - Are "core inventory", "dropped test" and "Release suite" defined with the exclusions each applies? [Clarity, Spec §Background]
- [ ] CHK003 - Is the dropped list's format (header, column values, order, uniqueness) specified exactly? [Clarity, Spec §FR-005]
- [ ] CHK004 - Is the behaviour with GATE_TEST_REGEX stated without ambiguity (replace, not combine)? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK005 - Do the spec, plan and contract name the same run-folder files and the same check test names? [Consistency, Spec §FR-003/FR-006/FR-007, contracts/gate-core-step.md]
- [ ] CHK006 - Are the counts (1078 inventory, 632 kept, 446 dropped) the same in spec, plan and research? [Consistency, Spec §SC-001]
- [ ] CHK007 - Is the waiver interplay consistent with the existing CR-01 rule for core steps? [Consistency, Spec §Edge Cases, research.md R5]
- [ ] CHK008 - Is the clarification that the gate does not compare with the committed list consistent with FR-003/FR-004? [Consistency, Spec §Clarifications]

## Failure Paths

- [ ] CHK009 - Is the gate's behaviour specified when a dropped test is missing from test-release (exit, message, no test run)? [Coverage, Spec §FR-004, contract]
- [ ] CHK010 - Is the behaviour specified when no test-release inventory exists? [Edge Case, Spec §FR-004]
- [ ] CHK011 - Does each check failure mode in FR-006/FR-007 have a planted self-test case named? [Coverage, Spec §FR-008]

## Unchanged Guards

- [ ] CHK012 - Are the core test preset, CI workflows, governance.qt_free_core and the mg_core link check explicitly required to stay unchanged? [Completeness, Spec §FR-009]
- [ ] CHK013 - Is the CI decision (no change) traced to the plan row and justified? [Traceability, Spec §Clarifications]
- [ ] CHK014 - Is the CLAUDE.md wording dependency recorded as out of scope with its owner-confirmation condition? [Completeness, Spec §FR-011, §Assumptions]

## Evidence and Acceptance

- [ ] CHK015 - Is the source of the dropped list and its validation (MG-769 run id, 0 mismatches) recorded? [Traceability, Spec §SC-003, research.md R2]
- [ ] CHK016 - Is the ledger acceptance (inventory listed, prefixes only, excluded present in test-release) mapped to requirements? [Traceability, Spec §FR-001/FR-003/FR-004]
- [ ] CHK017 - Is the time saving stated as an estimate to be measured, not a claim? [Measurability, Spec §SC-005]
- [ ] CHK018 - Are the evidence files of this feature (derivation note, targeted-test logs) named? [Completeness, plan.md]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
