# Test-layout Refactor Requirements Checklist: Capability layout moves of tests (MG-1033)

**Purpose**: Requirements-quality review of move safety, blockers, consumer completeness, check negatives and history
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Is the exact set of folders moved in this feature listed, with each destination? [Completeness, Spec §Clarifications Q1, data-model]
- [x] CHK002 - Are all record kinds that block a move enumerated (pins, dispositions, allow list, archives list, registration paths, checked guides)? [Completeness, Spec §FR-005, research R1]
- [x] CHK003 - Is the census of every round-named folder with exactly one disposition required as evidence? [Completeness, Spec §US3, SC-004]
- [x] CHK004 - Are relative path forms (folder named relative to the tests folder) included in the consumer requirement? [Completeness, Spec §FR-004, research R2]
- [x] CHK005 - Are the evidence files that prove name and result equality named? [Completeness, plan step 6, quickstart]

## Requirement Clarity

- [x] CHK006 - Is "identical test list" defined precisely (names, labels, properties, and which argument differences are allowed)? [Clarity, Spec §Clarifications Q3, FR-002]
- [x] CHK007 - Is a "reference" to an old path defined so that a fixture folder with the same tail is not a reference? [Clarity, Spec §Clarifications Q4, contract]
- [x] CHK008 - Is "active file" bounded by named folders, with history folders excluded by name? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK009 - Do the destinations in the spec clarifications match the data-model move map row for row? [Consistency]
- [x] CHK010 - Is the catalog origin requirement consistent between FR-008, the clarification and research R4? [Consistency]
- [x] CHK011 - Does "no product source change" (FR-009) agree with the check scanning `src/` (scan only, no edit)? [Consistency, Spec §FR-009, contract]

## Acceptance Criteria Quality

- [x] CHK012 - Are success criteria countable (0 added/removed names, 0 stale references, 100% dispositions)? [Measurability, Spec §SC-001..005]
- [x] CHK013 - Does every user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec §US1-3]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are the negative cases of the check (stale absolute, stale relative, missing new folder, old folder still present) specified? [Coverage, Spec §US2, contract]
- [x] CHK015 - Is a planted mutant in a moved test required to prove the moved test really runs from its new place? [Coverage, Spec §US2 scenario 4, research R5]
- [x] CHK016 - Is the name-clash case at an existing destination folder addressed? [Edge Case, Spec §Edge Cases, data-model]
- [x] CHK017 - Are tools that name a round folder as a prefix (Linux dev-only check) addressed? [Edge Case, Spec §Edge Cases, plan step 5]

## Non-Functional, Safety and Dependencies

- [x] CHK018 - Is the walk pruning of `.git`, `.claude`, `build`, `node_modules`, root `out` and `r6-holdout*` stated as a requirement? [Safety, Spec §FR-010]
- [x] CHK019 - Are history and frozen locations (`specs/`, `docs/`, ledger, `out/`, `.autonomy/evidence`, pins manifest, recorded archives) stated as not edited? [Safety, Spec §FR-004, FR-009, SC-005]
- [x] CHK020 - Are predecessors (MG-1004, MG-1007, MG-1029) and the concurrent MG-1030 file boundary stated? [Dependency, Spec §Input]
- [x] CHK021 - Is the rule that renames are a separate recorded relabel stated? [Assumption, Spec §FR-002]

## Notes

- Items are evaluated against spec.md, plan.md, research.md, data-model.md and contracts/checks.md before analyze.
