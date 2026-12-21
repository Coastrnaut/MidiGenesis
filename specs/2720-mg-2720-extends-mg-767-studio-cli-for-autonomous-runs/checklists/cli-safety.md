# CLI Contract, No-Promote Safety and Test Quality Checklist: MG-2720

**Purpose**: Unit tests for the requirements of `studio auto revise` and the whole-group no-promote matrix
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all flags of `auto revise`, their defaults and ranges specified? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 - Are all result fields named, including the record and its hash? [Completeness, Spec §FR-004]
- [ ] CHK003 - Is the constraint input format (fields, kinds, bounds, unknown fields) defined? [Completeness, Assumptions, data-model]
- [ ] CHK004 - Is what the branch holds when no round is accepted specified? [Completeness, Spec §FR-003, Edge Cases]
- [ ] CHK005 - Is the run numbering of `auto/revise-N` defined, separate from song and album runs? [Completeness, Spec §FR-003, Assumptions]

## Requirement Clarity

- [ ] CHK006 - Is "matched evaluation budget" defined as a number of rounds with a stated range? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is "the entire command and exit matrix" made concrete (which commands, which exit classes)? [Clarity, Spec §FR-010]
- [ ] CHK008 - Is "main unchanged" defined as an observable (main head and main history)? [Clarity, Spec §US2]
- [ ] CHK009 - Is "byte-identical" bounded to the result envelope with no clock or path in it? [Clarity, Spec §FR-008]

## Requirement Consistency

- [ ] CHK010 - Do the exit classes in FR-006 match the contract table and the clarifications (exit 0 verdicts)? [Consistency, Spec §FR-006]
- [ ] CHK011 - Is the parse (4) versus validation (5) split for constraint errors consistent between the edge cases and the contract? [Consistency, Spec §Edge Cases]
- [ ] CHK012 - Is the offline-only rule consistent with the rest of the auto group (no provider flag, 0 USD)? [Consistency, Spec §FR-002, SC-005]

## Acceptance Criteria Quality

- [ ] CHK013 - Is the planted fault for AC-1 stated so that it makes the test fail? [Measurability, Spec §FR-009, SC-002]
- [ ] CHK014 - Can SC-003's 100% coverage be measured against a source of truth for the command list? [Measurability, Spec §SC-003]
- [ ] CHK015 - Are Given/When/Then scenarios given for each user story? [Acceptance Criteria, Spec §US1, §US2]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Are refusal paths required to leave no branch, and is that observable? [Coverage, Spec §FR-005]
- [ ] CHK017 - Are the Qt-free host refusal and the locked-span (`not_located`) cases covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 - Is the brief re-check path (a round breaking the brief) covered? [Coverage, Spec §US1 scenario 4]

## Non-Functional, Safety and Dependencies

- [ ] CHK019 - Are the no-promote, draft-branch-only and no-provider rules stated as requirements, not only assumptions? [Safety, Spec §FR-007, §FR-002]
- [ ] CHK020 - Is the Qt-free core and dependency-direction constraint stated? [Constraint, Spec §FR-011]
- [ ] CHK021 - Are existing outputs (auto run, MG-682 record JSON) required to stay byte-identical? [Dependency, Clarifications, plan]
- [ ] CHK022 - Is the predecessor (MG-767 pass) and the rule-8 relation recorded? [Dependency, Spec header]

## Notes

- `/speckit-implement` reads this state; it does not change the markers.
