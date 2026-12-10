# Test-Honesty and Governance Checklist: Invariant-only tests for the 18 entries (MG-1016)

**Purpose**: Validate that the requirements for the retained-invariant map and the invariant tests are complete,
clear, consistent and honest before implementation.
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean
implementation is complete. `/speckit-implement` reads these markers and does not change them.

Defaults taken (autonomous run): depth Standard; audience reviewer; focus map coverage and test honesty.

## Requirement Completeness

- [ ] CHK001 Are all 20 covered entries (18 invariant-tests rows plus E29 and E31) identified by a rule that can be computed from the crosswalk? [Completeness, Spec §FR-002]
- [ ] CHK002 Are every column of a map row and its allowed values defined? [Completeness, Spec §FR-001, data-model.md]
- [ ] CHK003 Are all map-check failure kinds listed, each with what the failure names? [Completeness, Spec §FR-003]
- [ ] CHK004 Is a planted self-test required for every listed map-check failure? [Completeness, Spec §FR-004]
- [ ] CHK005 Are the recorded dev cases each invariant test uses named? [Completeness, plan research R2]
- [ ] CHK006 Is the mutant for each new test defined (what changes, which check must fail)? [Completeness, Spec §FR-009, research R3]

## Requirement Clarity

- [ ] CHK007 Is the difference between `retained`, `harness` and `pending` defined so a reviewer can classify a row without judgement calls about naming? [Clarity, Spec §FR-012, data-model.md]
- [ ] CHK008 Is "not yet retirable" defined by a mechanical rule? [Clarity, Spec §FR-003, data-model.md]
- [ ] CHK009 Are the expected values of each acceptance scenario stated as concrete numbers or names (n 24, n 23, main-12, main-07.json, estimate 0, n 15)? [Clarity, Spec §US2-US4]
- [ ] CHK010 Is "a named test exists" defined against a specific source (the configured test list of the same build tree)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK011 Do the CTest names agree across spec, plan, contract and quickstart? [Consistency]
- [ ] CHK012 Does the E42 refusal shape in Clarifications (exit 5, `entry.validation.steps`, brief named) agree with US3 scenario 2? [Consistency, Spec §US3]
- [ ] CHK013 Is the file location (`tests/evidence/entries/minv/`) consistent with the plan entry's `tests/evidence/entries/m*` scope and FR-010? [Consistency, Spec §FR-010]
- [ ] CHK014 Do the successors named for `pending` rows agree with the MG-1015 crosswalk successors (MG-1085, F13, F34)? [Consistency, Spec §Edge Cases]

## Test Honesty

- [ ] CHK015 Do requirements state that expected values are hand-written and not computed with the code under test? [Honesty, Spec §FR-005..FR-007]
- [ ] CHK016 Is it explicit that `harness` rows are not a retained proof and block retirement until ported? [Honesty, Spec §US1 AS5, §US2 AS4]
- [ ] CHK017 Is a partial retained test required to say so (notes) rather than claim the whole invariant? [Honesty, research R5]
- [ ] CHK018 Is AC05's open estimand decision recorded as open, with the test asserting only the merged contract? [Honesty, Spec §Assumptions, §US4]
- [ ] CHK019 Is a missing or hash-mismatched recorded archive required to fail rather than skip? [Honesty, Spec §Edge Cases]

## Scope and Governance Constraints

- [ ] CHK020 Is the dev/planted-inputs-only rule stated with the forbidden inputs named (out/, holdout, provider, registered run, studio process)? [Constraint, Spec §FR-008]
- [ ] CHK021 Is the no-change list explicit (entry code, registration files, scripts/experiments, tests/r6, the crosswalk)? [Constraint, Spec §FR-010, §SC-005]
- [ ] CHK022 Are the C++/CMake-only and Qt-free constraints stated? [Constraint, Spec §FR-011]
- [ ] CHK023 Is the oracle allow-list governance (registration through the converted-test helper) covered in the plan? [Constraint, plan Technical Context]
- [ ] CHK024 Are the scratch folders' location and removal stated? [Constraint, Spec §FR-008]

## Acceptance Criteria Quality

- [ ] CHK025 Are SC-001..SC-005 each measurable with a count? [Measurability, Spec §SC]
- [ ] CHK026 Does every acceptance reference (AC02, AC04, AC05) map to at least one user story and FR? [Traceability]

## Dependencies and Assumptions

- [ ] CHK027 Is the dependency on MG-1015 (crosswalk rows, `evidence.r8_call_provenance`) stated? [Dependency, Spec input, research R5]
- [ ] CHK028 Is the assumption that the recorded archives stay until MG-1085 stated, with what happens when they move? [Assumption, Spec §Assumptions]
- [ ] CHK029 Is the E06/E29 port gap stated as MG-1085's precondition rather than silently dropped? [Assumption, Spec §Assumptions]
