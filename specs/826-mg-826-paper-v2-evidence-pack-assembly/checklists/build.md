# Build Requirements Quality Checklist: Paper v2 evidence pack assembly

**Purpose**: Unit tests for the requirements of the release driver (build domain: tooling, outputs, exit codes,
boundaries, tests)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/release-cli.md](../contracts/release-cli.md)

`[x]` means the reviewer judged the requirement text satisfies the item; it says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 Are all outputs of the release named with their location (manifest, README, tables, claim table, family table, lineage, CLI reference, drift and citation reports)? [Completeness, Spec §FR-001, Plan §Technical Context]
- [x] CHK002 Is the order of the assembly steps specified, including which step produces the bundle the others read? [Completeness, Spec §FR-001, Plan §Summary]
- [x] CHK003 Are all manifest fields required by R6-090 listed (source commit, preset, compiler, content and environment roots, entries, E26, reproduce, self-check, drift)? [Completeness, Spec §FR-002, Data model]
- [x] CHK004 Is the release check's set of defect codes defined, each with the condition that raises it? [Completeness, Spec §FR-005, Plan §D7]
- [x] CHK005 Are the evidence files of the feature (release-selfcheck.json) named, with where they go and that they are not committed? [Completeness, Plan §Technical Context, Quickstart]
- [x] CHK006 Is the ctest registration location and the three named tests specified? [Completeness, Spec §SC-005, Plan §Testing]

## Requirement Clarity

- [x] CHK007 Is the reuse key enumerated field by field, and is binary sha256 explicitly excluded? [Clarity, Spec §FR-004]
- [x] CHK008 Is "driving-tree commit differs" defined precisely enough to decide reuse (equality vs ancestry)? [Clarity, Ambiguity, Spec §US3, Plan §D3]
- [x] CHK009 Is "of record" defined with the exact conditions under which a release is or is not of record? [Clarity, Spec §FR-011, Plan §D1]
- [x] CHK010 Is it clear which adjusted p (family or round level) appears in an entry row, and when it is null? [Clarity, Spec §FR-002, Plan §D5]
- [x] CHK011 Are the outcome values of `assemble` and `check` enumerated? [Clarity, Contract]

## Requirement Consistency

- [x] CHK012 Are the exit codes consistent between spec FR-009, the plan and the contract (0/2/3/5 only, verdict in outcome)? [Consistency]
- [x] CHK013 Is the "drift never fails" rule consistent between FR-007, the check's defect list and the assembly outcomes? [Consistency, Spec §FR-007, Plan §D6-D7]
- [x] CHK014 Is the Holm rule (per family, round level, not_run with p = 1 and named) stated identically in spec and plan and attributed to one computation? [Consistency, Spec §FR-003, Research §R3]
- [x] CHK015 Is the docs/lab/paper/ read-only rule consistent between spec, plan and contract? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK016 Are SC-001..SC-005 measurable with counts or exact outcomes? [Measurability, Spec §SC]
- [x] CHK017 Does every acceptance scenario of R6-090 map to a user story scenario or an FR? [Traceability]

## Scenario and Edge Case Coverage

- [x] CHK018 Are requirements defined for a pipeline run that produces no bundle (run failed)? [Coverage, Exception Flow, Gap]
- [x] CHK019 Are requirements defined for missing evidence-build record, non-offline entries, optional extensions and an unreadable input? [Coverage, Spec §Edge Cases]
- [x] CHK020 Is the behaviour defined when a step (reproduce, drift, citations) cannot run, so nothing is silently skipped? [Coverage, Plan §D2, §D6]

## Non-Functional, Boundaries, Dependencies

- [x] CHK021 Are the offline, no-spend, no-publication and no-holdout constraints stated? [Non-Functional, Spec §FR-010, Plan §Constraints]
- [x] CHK022 Is the change boundary stated (Python in scripts/experiments only, no src/, CMake only for the feature's test registration, Qt-free core untouched)? [Boundary, Plan §Constitution Check]
- [x] CHK023 Are the predecessor instruments and the run hold (MG-769, E26 last) documented? [Dependency, Spec §Run hold, §Assumptions]
- [x] CHK024 Is a time budget stated for the assembly and the check? [Non-Functional, Plan §Performance Goals]
- CHK001, CHK004, CHK008, CHK010, CHK013, CHK018: spec FR-001/002/004/005, Edge Cases and plan D6/D7 fixed before ticking (2026-12-06).
