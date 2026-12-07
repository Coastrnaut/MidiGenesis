# Requirements Review Checklist: `studio analyze form-score` (MG-920)

**Purpose**: Reviewer check of requirement quality (equivalence with e02, CLI contract, refusals, no-peek inputs,
real-shaped inputs, determinism) before tasks and implementation
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.

## Requirement Completeness

- [x] CHK001 Are all e02 functions being replaced (bar_vectors, segment, canon, form_score) named with their reference file? [Completeness, Spec §Input, FR-002, FR-004]
- [x] CHK002 Are the registered segmentation constants listed with their values and stated as not overridable? [Completeness, Spec §FR-002, Assumptions]
- [x] CHK003 Is the SMF reading rule specified (chunks, running status, velocity-0 on, pairing, sort order, metre map)? [Completeness, Spec §FR-003]
- [x] CHK004 Are the output fields, their types and their null rules documented? [Completeness, Spec §FR-001, FR-004, FR-005, contracts/form-score-cli.md]
- [x] CHK005 Is the catalog registration specified for both hosts with envelope, exit codes, schemas, side effect and examples? [Completeness, Spec §FR-006]
- [x] CHK006 Are the generated documents (command catalog, action audit, client wrapper) and the rule that only generators write them stated? [Completeness, Spec §FR-006]
- [x] CHK007 Is the path-map row for E02's pinned segmentation path (old path, new command, evidence) required? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK008 Is "dev songs" defined as a concrete input set? [Clarity, Spec §Assumptions, SC-001]
- [x] CHK009 Is "flat-arm floor of 0" defined with how the flat input is made and what target it is scored against? [Clarity, Spec §US1-2, SC-002]
- [x] CHK010 Is the target token syntax unambiguous (characters, commas, `-`, exact comparison)? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK011 Is the float-addition rule stated precisely enough to reproduce identical values? [Clarity, Spec §FR-002, Clarifications]

## Requirement Consistency

- [x] CHK012 Do the refusal exit codes in User Story 3, the edge cases and the contract agree? [Consistency, Spec §US3, Edge Cases, contract]
- [x] CHK013 Is the empty-target behaviour consistent between User Story 2 and FR-004/FR-005? [Consistency, Spec §US2, FR-004, FR-005]
- [x] CHK014 Are the test names identical in the spec, plan and the round plan's acceptance? [Consistency, Spec §SC-005, plan]

## Acceptance Criteria Quality

- [x] CHK015 Is equivalence measurable as per-field identity with no tolerance, on a named input set? [Measurability, Spec §SC-001]
- [x] CHK016 Is determinism measurable across runs and hosts (byte-identical)? [Measurability, Spec §SC-003]
- [x] CHK017 Does every user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §US1-3]

## Scenario and Edge Case Coverage

- [x] CHK018 Are empty songs, songs under 4 bars, unmatched note-ons, multiple metres and ties covered? [Coverage, Spec §Edge Cases]
- [x] CHK019 Are oversize, non-SMF and truncated inputs covered with codes? [Coverage, Spec §US3, Edge Cases]
- [x] CHK020 Is the no-target (segmentation only) flow covered? [Coverage, Spec §US2]

## Non-Functional, No-Peek and Real-Shaped Inputs

- [x] CHK021 Are allowed inputs restricted to D and S classes, excluding R6-004 songs, registered inputs, the holdout and its backup? [Coverage, Spec §FR-010, FR-011]
- [x] CHK022 Is equivalence-checklist condition 9 (fields read appear in real studio output in a test) applied to this command's inputs? [Coverage, Spec §FR-012]
- [x] CHK023 Are output privacy and determinism rules stated (no clock, host, directory; canonical JSON)? [Non-Functional, Spec §FR-007]
- [x] CHK024 Are offline and read-only behaviour stated? [Non-Functional, Spec §FR-008]
- [x] CHK025 Is the Qt-free core placement stated as a constraint? [Constraint, Spec §FR-009]

## Dependencies and Assumptions

- [x] CHK026 Is the predecessor (MG-752) and its role stated? [Dependency, Spec §Assumptions]
- [x] CHK027 Is it stated that e02/analysis.py stays unchanged until the migration feature? [Dependency, Spec §FR-013]
- [x] CHK028 Is the reference Python version (3.12 summation) recorded as an assumption? [Assumption, Spec §Assumptions]

## Notes

- Reviewed 2026-12-07 by the slot agent against spec, plan, data model and contract: 28/28 met after one fix
  (CHK009: the flat-arm case now names how the flat input and its target are made, and SC-002 compares with e02
  instead of asserting 0 for every flat case).
- `/speckit-implement` reads this checklist's state; it does not change markers.
