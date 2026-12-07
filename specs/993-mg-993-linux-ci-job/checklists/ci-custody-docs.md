# CI, Custody Guard and Runbook Requirements Checklist: MG-993

**Purpose**: Unit tests for the requirements of MG-993 (Linux CI job, no-registered-inputs guard, build docs, Track B runbook)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [ ] CHK001 - Are the runner, compiler, preset names and test command of the Linux job all specified? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are triggers, path filters, permissions, concurrency and time limit specified for the Linux job? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the source of every build dependency (packages, Qt version and kit) stated? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is every forbidden reference of the guard enumerated? [Completeness, Spec §FR-007]
- [ ] CHK005 - Are all required statements of the runbook enumerated? [Completeness, Spec §FR-011]
- [ ] CHK006 - Are the contents of the build guide's Linux section enumerated? [Completeness, Spec §FR-010]

## Requirement Clarity

- [ ] CHK007 - Is "Linux workflow" defined by an observable property of the file? [Clarity, Spec §Clarifications, §FR-007]
- [ ] CHK008 - Is "only if already installed" for the compiler cache defined, including the log message in both cases? [Clarity, Spec §FR-004]
- [ ] CHK009 - Is "registered entry run" defined by concrete invocation markers? [Clarity, Spec §FR-007]
- [ ] CHK010 - Is "before the Windows record exists" resolved (unconditional now, lifted only by a later explicit change)? [Clarity, Spec §FR-009]

## Requirement Consistency

- [ ] CHK011 - Is the "windows-ci unchanged" requirement consistent across FR-006, SC-002 and the user story? [Consistency]
- [ ] CHK012 - Are the planted-case counts consistent between FR-008/FR-012 and SC-003? [Consistency]
- [ ] CHK013 - Is the no-continue-on-error decision consistent with the edge case on Linux test failures? [Consistency, Spec §Clarifications, §Edge Cases]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Is the case of an absent compiler cache on the runner addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the unavailability of a new-enough Qt in the runner's package archive addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is the absence of the Track B comparators on main today addressed in the runbook requirements? [Edge Case, Spec §Edge Cases, §Assumptions]
- [ ] CHK017 - Is the guard's scope boundary (Windows workflow and the guard's own planted cases out of scope) stated? [Coverage, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK018 - Are no-paid-runner, no-secret and no-self-hosted-runner constraints stated? [Security, Spec §FR-014]
- [ ] CHK019 - Is the dependency on the lead's confirmation of the first green run stated with the reason (no Linux toolchain, no push)? [Assumption, Spec §Assumptions, §SC-001]
- [ ] CHK020 - Is the research ownership of reproduction-rules.md respected (linked, not edited)? [Dependency, Spec §Assumptions]
- [ ] CHK021 - Is the C++/CMake tooling constraint stated for the new checks? [Constraint, Spec §FR-013]

## Notes

- Evaluated by the feature agent before `/speckit-analyze` (CLAUDE.md lesson 2026-12-03).
