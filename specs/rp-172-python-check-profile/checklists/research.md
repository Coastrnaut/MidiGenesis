# Research Requirements Quality Checklist: RP-172 Python check profile

**Purpose**: Unit tests for the requirements of the RP-172 study: evidence traceability, measurement validity, scope boundary, CI cause classification and fix/acceptance completeness
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Is the set of checks to profile enumerated so that its size can be counted (21 distinct checks)? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the evidence kinds a root cause must cite (top cumulative functions, file opens, launches by kind, listings) named? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK003 - Is the treatment of the non-Python hygiene check (cmake -P) specified? [Completeness, Spec §FR-003]
- [x] CHK004 - Is a total-saving requirement stated, including a wall-time effect estimate? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "expected saving" defined by a formula with a stated baseline? [Clarity, Spec §Clarifications, §FR-006]
- [x] CHK006 - Is "whole-repo walk or scan" defined with countable criteria? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the acceptance ceiling defined numerically (projected time plus headroom, minimum)? [Clarity, Spec §Clarifications]
- [x] CHK008 - Are the CI cause classes (PowerShell 5.1 vs 7, timeout, environment, other) listed explicitly? [Clarity, Spec §FR-005, data-model CiRun]

## Requirement Consistency

- [x] CHK009 - Do the timing requirements (exact CTest command line) and the traced-run form (serial in-process) state how they differ and are both reported? [Consistency, Spec §FR-002, §Edge Cases]
- [x] CHK010 - Is the RP-166 MG-638 time used consistently as the saving baseline in spec, data model and contract? [Consistency, Spec §FR-006, data-model.md]

## Acceptance Criteria Quality

- [x] CHK011 - Does each fix require both a verdict condition and a time ceiling, including seeded-defect detection for negative tests? [Acceptance Criteria, Spec §FR-006]
- [x] CHK012 - Are the success criteria countable (21 of 21, 2-3 run ids, word cap)? [Measurability, Spec §SC-001..SC-005]

## Scenario and Edge Case Coverage

- [x] CHK013 - Is the behaviour defined when a check cannot run in the worktree (missing probe binary)? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is machine contention with an engineering gate addressed (priority, concurrency, labelling)? [Edge Case, Spec §Edge Cases, plan Constraints]
- [x] CHK015 - Is the difference between the research worktree tree and the shared-checkout tree acknowledged where it affects timings? [Assumption, Spec §Assumptions]
- [x] CHK016 - Is it required to say whether the owner_scripts cause persists after the existing fix commit? [Coverage, Spec §Clarifications]

## Non-Functional, Scope and Privacy

- [x] CHK017 - Are the write boundaries (allowed output paths) and the no-product-change rule stated? [Scope, Spec §FR-008, §FR-009]
- [x] CHK018 - Is network use limited to read-only `gh run list/view`, with no provider calls and no secret files read? [Security, Spec §FR-009, plan Constitution Check]
- [x] CHK019 - Is evidence traceability required for every number (source file named)? [Traceability, Spec §SC-005, contracts/doc-sections.md]
- [x] CHK020 - Is the length of CI log quotes bounded? [Privacy, Spec §User Story 2]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
