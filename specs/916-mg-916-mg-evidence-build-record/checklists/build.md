# Build Record Requirements Quality Checklist: mg_evidence build freeze/check

**Purpose**: Validate that the MG-916 requirements are complete, clear and testable before implementation
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality item satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 - Are all outcomes of the record check (pre_freeze, build_input_after_freeze, history_missing, record_incomplete, ok) named? [Completeness, Spec §US1, §FR-001]
- [x] CHK002 - Are all outcomes of the after-products check (predecessor_open, checked_list_differs) named with their source lists? [Completeness, Spec §US1, §FR-006]
- [x] CHK003 - Are all outcomes of the configurations check, including runner_check_failed, named? [Completeness, Spec §US1, §FR-004]
- [x] CHK004 - Is the build-input path rule stated exactly? [Completeness, Spec §FR-002]
- [x] CHK005 - Are the required record and configuration fields enumerated or referenced to one source? [Completeness, Spec §FR-003, data-model.md]
- [x] CHK006 - Are the four precondition outcomes and the content of an ok verdict specified? [Completeness, Spec §US2, §FR-005]
- [x] CHK007 - Is the evidence log named by path with the oracle outputs? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK008 - Is "passed" for a required id defined (pass, or not_applicable without revision, with an existing ancestor revision)? [Clarity, Spec §FR-006]
- [x] CHK009 - Is "main" defined for the on-main rule? [Clarity, Spec §Clarifications]
- [x] CHK010 - Is the refusal of the build path (no --check-only, --rebuild, --rehearse) stated with its exit? [Clarity, Spec §US2 scenario 3, §FR-005]
- [x] CHK011 - Is the source of the cli.md envelope field list defined? [Clarity, Spec §Clarifications, §FR-007]

## Requirement Consistency

- [x] CHK012 - Are exits consistent between Clarifications, FR-001, Edge Cases and the contract? [Consistency, Spec §FR-001, contracts/build-cli.md]
- [x] CHK013 - Does the "nothing here runs the freeze" scope agree across spec, plan and research D1? [Consistency, Spec §Assumptions, research.md D1]

## Acceptance Criteria Quality

- [x] CHK014 - Are planted case counts given (at least 12 check cases, four precondition outcomes)? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK015 - Is cli.md identity measurable (byte for byte, LF) and a stale file defined as failing? [Measurability, Spec §SC-003, §US3]
- [x] CHK016 - Is the unchanged governance test named in the acceptance? [Measurability, Spec §SC-004, §FR-009]

## Edge Case Coverage

- [x] CHK017 - Are invalid JSON record, missing ledger, unknown commit, shallow clone and absent local binaries covered? [Edge Case, Spec §Edge Cases]

## Non-Functional: Safety and Determinism

- [x] CHK018 - Is it stated that the holdout is never read (record names only the committed hash file; tests use a planted file)? [Safety, Spec §Edge Cases, §FR-010]
- [x] CHK019 - Is it stated that no freeze, build or provider call happens? [Safety, Spec §FR-005, §FR-010]
- [x] CHK020 - Are read-only git, Qt-free, network-free and no-clock rules stated? [Constraint, Spec §FR-005, §FR-008, §FR-009]
- [x] CHK021 - Is it stated that evidence.py stays unchanged here? [Scope, Spec §FR-009]

## Dependencies and Assumptions

- [x] CHK022 - Is the MG-915 evidence-build check dependency and the later owner of the build path named? [Dependency, Spec §Assumptions]

## Notes

- Evaluated 2026-12-07 against spec.md, plan.md, research.md, data-model.md and contracts/build-cli.md; every item met
  after the clarify session (exits, main ref, envelope fields).
