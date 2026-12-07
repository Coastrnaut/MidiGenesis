# Platform and Test-Honesty Requirements Checklist: MG-992 portable tests

**Purpose**: Unit tests for the requirements of MG-992 (test honesty off Windows, platform behaviour, Windows non-regression)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 - Are the test areas in scope (core, cli, research, governance, repo_check, ledger) named explicitly? [Completeness, Spec §Input, §FR-007]
- [x] CHK002 - Is the minimum content of the first Windows-only registry stated by test name or facility? [Completeness, Spec §FR-007]
- [x] CHK003 - Are the rules the governance check enforces listed one by one? [Completeness, Spec §FR-005]
- [x] CHK004 - Are the planted negative cases enumerated with their count? [Completeness, Spec §FR-006, §SC-002]
- [x] CHK005 - Is the evidence log or output by which a reviewer reads the skip reasons on Linux named? [Completeness, Spec §US1 scenario 2]

## Requirement Clarity

- [x] CHK006 - Is "named reason" defined with a measurable property (where it is stored and a minimum length)? [Clarity, Spec §FR-002]
- [x] CHK007 - Is "skipped" defined as a specific reported state that cannot be counted as a pass? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK008 - Is "unchanged on Windows" defined by the test attributes that must not change? [Clarity, Spec §FR-004]
- [x] CHK009 - Is "stale registry entry" defined, including the platform on which absence is a defect? [Clarity, Spec §Edge Cases, §US3]

## Requirement Consistency

- [x] CHK010 - Are the Clarifications (Disabled plus reason; check on every platform) reflected in the FRs without contradiction? [Consistency, Spec §Clarifications, §FR-003, §FR-005]
- [x] CHK011 - Is the Windows test-count expectation consistent between US2, SC-001 and FR-004? [Consistency]
- [x] CHK012 - Is the rule that product portability defects are not hidden behind the label consistent between Edge Cases, FR-008 and Assumptions? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are tests registered only when an optional tool or target exists addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are scripts with an existing non-Windows branch that prints a pass line addressed? [Edge Case, Spec §FR-008a]
- [x] CHK015 - Is library-dependent behaviour on Linux addressed (library_unspecified, never a pass)? [Coverage, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK016 - Is the no-registered-inputs / no-holdout rule stated for this feature? [Security, Spec §FR-010]
- [x] CHK017 - Is the C++/CMake tooling constraint (no Python check) stated? [Constraint, Spec §FR-009]
- [x] CHK018 - Is the dependency on the MG-993 CI job for Linux verification stated as an assumption with who confirms it? [Assumption, Spec §Assumptions]
- [x] CHK019 - Is a time bound for the governance check stated? [Non-Functional, Spec §SC-005]

## Notes

- Evaluated by the feature agent before `/speckit-analyze` (CLAUDE.md lesson 2026-12-03).
