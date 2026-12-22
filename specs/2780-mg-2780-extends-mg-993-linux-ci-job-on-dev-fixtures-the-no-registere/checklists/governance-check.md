# Governance Check Requirements Checklist: MG-2780 separate macOS CI workflow

**Purpose**: Unit tests for the requirements of the two workflow checks and the deferred ACs
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfies the item; it says nothing about implementation progress.

## Requirement Completeness

- [ ] CHK001 Is every planted fault named for AC-1 and AC-3 with its expected outcome? [Completeness, Spec §FR-003, SC-002]
- [ ] CHK002 Is the MG-993 passed state stated as a planted copy for both parts? [Completeness, Spec §Clarifications]
- [ ] CHK003 Are the OK and FAIL output lines specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 Is "a job that runs cmake or ctest" defined so that names like `cmake_minimum_required` do not count? [Clarity, Spec §Clarifications]
- [ ] CHK005 Is "macOS runner" defined by a concrete label rule? [Clarity, Spec §FR-001]
- [ ] CHK006 Is the set of workflow files for the name rule defined? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK007 Do AC-1 and AC-3 check different sides, so the tests are not duplicates? [Consistency, Spec §Assumptions]
- [ ] CHK008 Is the allowance for the `qt-retry` control job consistent with FR-001? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK009 Are planted counts measurable (4 and 3)? [Measurability, Spec §SC-002]
- [ ] CHK010 Is "no CI edit" verifiable by a diff? [Measurability, Spec §SC-003]

## Scope and Deferred Work

- [ ] CHK011 Are AC-2 and AC-4 stated as not built, with the reason and a proposed split, rather than silently dropped? [Completeness, Spec §Scope]
- [ ] CHK012 Does the spec state that the feature cannot be recorded pass until AC-2/AC-4 are split off or done? [Assumption, Spec §Assumptions]

## Edge Cases and Constraints

- [ ] CHK013 Are comments, expression runner labels and control jobs covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is it stated that the checks download nothing and change no file under `.github/`? [Non-Functional, Spec §FR-005, Edge Cases]
- [ ] CHK015 Is the first-line `cmake_minimum_required(VERSION 3.25)` rule stated? [Constraint, Spec §FR-006]
- [ ] CHK016 Are the test names the ledger names `backlog.r8_507.ac01` and `backlog.r8_507.ac03`? [Traceability, Spec §US1-US2]

## Notes

- Reviewed after generation; `/speckit-implement` reads these markers and does not change them.
