# Test-Honesty and Governance Checklist: Invariant-only tests for the 18 entries (MG-1016)

**Purpose**: Validate that the requirements for the retained-invariant map and the invariant tests are complete,
clear, consistent and honest before implementation.
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean
implementation is complete. `/speckit-implement` reads these markers and does not change them.

Defaults taken (autonomous run): depth Standard; audience reviewer; focus map coverage and test honesty.

## Requirement Completeness

- [x] CHK001 Are all 20 covered entries (18 invariant-tests rows plus E29 and E31) identified by a rule that can be computed from the crosswalk? [Completeness, Spec §FR-002]
- [x] CHK002 Are every column of a map row and its allowed values defined? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK003 Are all map-check failure kinds listed, each with what the failure names? [Completeness, Spec §FR-003]
- [x] CHK004 Is a planted self-test required for every listed map-check failure? [Completeness, Spec §FR-004]
- [x] CHK005 Are the recorded dev cases each invariant test uses named? [Completeness, plan research R2]
- [x] CHK006 Is the mutant for each new test defined (what changes, which check must fail)? [Completeness, Spec §FR-009, research R3]

## Requirement Clarity

- [x] CHK007 Is the difference between `retained`, `harness` and `pending` defined so a reviewer can classify a row without judgement calls about naming? [Clarity, Spec §FR-012, data-model.md]
- [x] CHK008 Is "not yet retirable" defined by a mechanical rule? [Clarity, Spec §FR-003, data-model.md]
- [x] CHK009 Are the expected values of each acceptance scenario stated as concrete numbers or names (n 24, n 23, main-12, main-07.json, estimate 0, n 15)? [Clarity, Spec §US2-US4]
- [x] CHK010 Is "a named test exists" defined against a specific source (the configured test list of the same build tree)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK011 Do the CTest names agree across spec, plan, contract and quickstart? [Consistency]
- [x] CHK012 Does the E42 refusal shape in Clarifications (exit 5, `entry.validation.steps`, brief named) agree with US3 scenario 2? [Consistency, Spec §US3]
- [x] CHK013 Is the file location (`tests/evidence/entries/minv/`) consistent with the plan entry's `tests/evidence/entries/m*` scope and FR-010? [Consistency, Spec §FR-010]
- [x] CHK014 Do the successors named for `pending` rows agree with the MG-1015 crosswalk successors (MG-1085, F13, F34)? [Consistency, Spec §Edge Cases]

## Test Honesty

- [x] CHK015 Do requirements state that expected values are hand-written and not computed with the code under test? [Honesty, Spec §FR-005..FR-007]
- [x] CHK016 Is it explicit that `harness` rows are not a retained proof and block retirement until ported? [Honesty, Spec §US1 AS5, §US2 AS4]
- [x] CHK017 Is a partial retained test required to say so (notes) rather than claim the whole invariant? [Honesty, research R5]
- [x] CHK018 Is AC05's open estimand decision recorded as open, with the test asserting only the merged contract? [Honesty, Spec §Assumptions, §US4]
- [x] CHK019 Is a missing or hash-mismatched recorded archive required to fail rather than skip? [Honesty, Spec §Edge Cases]

## Scope and Governance Constraints

- [x] CHK020 Is the dev/planted-inputs-only rule stated with the forbidden inputs named (out/, holdout, provider, registered run, studio process)? [Constraint, Spec §FR-008]
- [x] CHK021 Is the no-change list explicit (entry code, registration files, scripts/experiments, tests/r6, the crosswalk)? [Constraint, Spec §FR-010, §SC-005]
- [x] CHK022 Are the C++/CMake-only and Qt-free constraints stated? [Constraint, Spec §FR-011]
- [x] CHK023 Is the oracle allow-list governance (registration through the converted-test helper) covered in the plan? [Constraint, plan Technical Context]
- [x] CHK024 Are the scratch folders' location and removal stated? [Constraint, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK025 Are SC-001..SC-005 each measurable with a count? [Measurability, Spec §SC]
- [x] CHK026 Does every acceptance reference (AC02, AC04, AC05) map to at least one user story and FR? [Traceability]

## Dependencies and Assumptions

- [x] CHK027 Is the dependency on MG-1015 (crosswalk rows, `evidence.r8_call_provenance`) stated? [Dependency, Spec input, research R5]
- [x] CHK028 Is the assumption that the recorded archives stay until MG-1085 stated, with what happens when they move? [Assumption, Spec §Assumptions]
- [x] CHK029 Is the E06/E29 port gap stated as MG-1085's precondition rather than silently dropped? [Assumption, Spec §Assumptions]

## Notes

- Reviewed 2026-12-09 (feature agent, autonomous run) against spec.md, plan.md, research.md, data-model.md and
  contracts/invariant-map.md, and against the repository: the recorded cases named in research R2 exist in the
  extracted archives (E17 crash-seed, crash-song, void-crash-song; E42 changed-set, perfect, parse-failure-and-crash;
  E31 support), and the E42 refusal is exit 5 `entry.validation.steps` naming the brief
  (tools/evidence/entries/e42.cpp, paraphrase count check).
- Fixed in the spec during review: CHK011 (FR-004 now names `evidence.r8_invariant_map_selftest`), CHK017 (FR-001
  requires `partial` in notes and keeps the harness row), CHK027 (Assumptions states the MG-1015 dependency).
- All 29 items pass after those fixes.
