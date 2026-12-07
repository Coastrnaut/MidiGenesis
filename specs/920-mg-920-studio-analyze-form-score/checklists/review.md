# Requirements Review Checklist: `studio analyze form-score` (MG-920)

**Purpose**: Reviewer check of requirement quality (equivalence with e02, CLI contract, refusals, no-peek inputs,
real-shaped inputs, determinism) before tasks and implementation
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [ ] CHK001 Are all e02 functions being replaced (bar_vectors, segment, canon, form_score) named with their reference file? [Completeness, Spec §Input, FR-002, FR-004]
- [ ] CHK002 Are the registered segmentation constants listed with their values and stated as not overridable? [Completeness, Spec §FR-002, Assumptions]
- [ ] CHK003 Is the SMF reading rule specified (chunks, running status, velocity-0 on, pairing, sort order, metre map)? [Completeness, Spec §FR-003]
- [ ] CHK004 Are the output fields, their types and their null rules documented? [Completeness, Spec §FR-001, FR-004, FR-005, contracts/form-score-cli.md]
- [ ] CHK005 Is the catalog registration specified for both hosts with envelope, exit codes, schemas, side effect and examples? [Completeness, Spec §FR-006]
- [ ] CHK006 Are the generated documents (command catalog, action audit, client wrapper) and the rule that only generators write them stated? [Completeness, Spec §FR-006]
- [ ] CHK007 Is the path-map row for E02's pinned segmentation path (old path, new command, evidence) required? [Completeness, Spec §FR-011]

## Requirement Clarity

- [ ] CHK008 Is "dev songs" defined as a concrete input set? [Clarity, Spec §Assumptions, SC-001]
- [ ] CHK009 Is "flat-arm floor of 0" defined with how the flat input is made and what target it is scored against? [Clarity, Spec §US1-2, SC-002]
- [ ] CHK010 Is the target token syntax unambiguous (characters, commas, `-`, exact comparison)? [Clarity, Spec §FR-004, Clarifications]
- [ ] CHK011 Is the float-addition rule stated precisely enough to reproduce identical values? [Clarity, Spec §FR-002, Clarifications]

## Requirement Consistency

- [ ] CHK012 Do the refusal exit codes in User Story 3, the edge cases and the contract agree? [Consistency, Spec §US3, Edge Cases, contract]
- [ ] CHK013 Is the empty-target behaviour consistent between User Story 2 and FR-004/FR-005? [Consistency, Spec §US2, FR-004, FR-005]
- [ ] CHK014 Are the test names identical in the spec, plan and the round plan's acceptance? [Consistency, Spec §SC-005, plan]

## Acceptance Criteria Quality

- [ ] CHK015 Is equivalence measurable as per-field identity with no tolerance, on a named input set? [Measurability, Spec §SC-001]
- [ ] CHK016 Is determinism measurable across runs and hosts (byte-identical)? [Measurability, Spec §SC-003]
- [ ] CHK017 Does every user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §US1-3]

## Scenario and Edge Case Coverage

- [ ] CHK018 Are empty songs, songs under 4 bars, unmatched note-ons, multiple metres and ties covered? [Coverage, Spec §Edge Cases]
- [ ] CHK019 Are oversize, non-SMF and truncated inputs covered with codes? [Coverage, Spec §US3, Edge Cases]
- [ ] CHK020 Is the no-target (segmentation only) flow covered? [Coverage, Spec §US2]

## Non-Functional, No-Peek and Real-Shaped Inputs

- [ ] CHK021 Are allowed inputs restricted to D and S classes, excluding R6-004 songs, registered inputs, the holdout and its backup? [Coverage, Spec §FR-010, FR-011]
- [ ] CHK022 Is equivalence-checklist condition 9 (fields read appear in real studio output in a test) applied to this command's inputs? [Coverage, Spec §FR-012]
- [ ] CHK023 Are output privacy and determinism rules stated (no clock, host, directory; canonical JSON)? [Non-Functional, Spec §FR-007]
- [ ] CHK024 Are offline and read-only behaviour stated? [Non-Functional, Spec §FR-008]
- [ ] CHK025 Is the Qt-free core placement stated as a constraint? [Constraint, Spec §FR-009]

## Dependencies and Assumptions

- [ ] CHK026 Is the predecessor (MG-752) and its role stated? [Dependency, Spec §Assumptions]
- [ ] CHK027 Is it stated that e02/analysis.py stays unchanged until the migration feature? [Dependency, Spec §FR-013]
- [ ] CHK028 Is the reference Python version (3.12 summation) recorded as an assumption? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist's state; it does not change markers.
