# Policy Check Requirements Quality Checklist: MG-3064

**Purpose**: Unit tests for the requirements of the manual-only reproducibility policy check
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Are all three ledger acceptance criteria (AC-1, AC-2, AC-3) mapped to at least one requirement? [Completeness, Spec §FR-002..FR-008]
- [x] CHK002 Is every way the comparison could start without a person (push, pull request, schedule, default-on input, another job or workflow, CTest) named by a rule? [Completeness, Spec §FR-002..FR-006]
- [x] CHK003 Is the outcome for a reformatted or missing job block specified? [Gap, Edge Case]
- [x] CHK004 Is the open point (no equal-manifest record on main) stated with who closes it and where it is recorded? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK005 Is each reason word defined with the exact text that satisfies or breaks it? [Clarity, contracts/repro-policy.md]
- [x] CHK006 Is "comment" defined precisely enough that a rule cannot be met or broken by comment text? [Clarity, Spec §Edge Cases]
- [x] CHK007 Are the files allowed to name the manifest tool listed exhaustively? [Clarity, Spec §FR-006, plan]

## Requirement Consistency

- [x] CHK008 Do the planted faults of SC-002 match the reasons of FR-002..FR-008 one to one? [Consistency, Spec §SC-002]
- [x] CHK009 Is the success line text the same in spec, plan, contract and quickstart? [Consistency, Spec §FR-009]
- [x] CHK010 Is the pull_request decision consistent between the clarifications and FR-002/FR-004? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 Can each planted case be judged pass or fail from output text and exit code alone? [Measurability, Spec §FR-010]
- [x] CHK012 Is the time bound of the test quantified? [Measurability, Spec §SC-003]

## Non-Functional and Constraints

- [x] CHK013 Are read-only, offline, no-compiler, no-Python and no-download constraints stated as requirements? [Spec §FR-001]
- [x] CHK014 Is "no workflow, job, trigger or build flag change" stated and measurable on the diff? [Spec §FR-011, §SC-004]
- [x] CHK015 Are the repository governance needs of a new script and test (cmake_minimum_required, core-step list) recorded? [Dependency, Spec §Assumptions, plan]

## Notes

- Reviewed 2026-12-21 right after generation, before analyze. Fixed in the spec: CHK003 (edge case and reason
  `job-missing` added), CHK009 (FR-009 now names the exact line `repro_policy: OK (11 rules)`). All 15 items met.
