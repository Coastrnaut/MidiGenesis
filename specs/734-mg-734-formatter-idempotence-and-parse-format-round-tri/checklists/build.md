# Build Requirements Quality Checklist: Formatter idempotence and parse-format round-trip property suite

**Purpose**: Requirement-quality review (build domain set) before tasks; audience: the feature agent and the lead at merge; depth: merge gate
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Completeness

- [x] CHK001 - Does every user story carry Given/When/Then scenarios including a negative case? [Completeness, Spec §User Stories]
- [x] CHK002 - Are all five properties defined with their exact comparison (bytes, AST, SMF hash, text)? [Completeness, Spec §FR-001..FR-004]
- [x] CHK003 - Are the three input sets named with their sizes and sources? [Completeness, Spec §FR-001]
- [x] CHK004 - Is the skip rule (with reasons) defined for documents a property does not apply to? [Completeness, Spec §User Story 1, Edge Cases]
- [x] CHK005 - Is the counterexample record (property, seed, input hash, minimised text) fully specified? [Completeness, Spec §FR-005]

## Clarity

- [x] CHK006 - Is "1-minimal" defined so it can be checked? [Clarity, Spec §User Story 2, SC-003]
- [x] CHK007 - Is the patch used for P5 defined concretely (operation and target)? [Clarity, Spec §FR-004, Assumptions]
- [x] CHK008 - Is "shrunk to one track" stated as a measurable outcome? [Clarity, Spec §SC-002]
- [x] CHK009 - Is the comment normalisation stated so P1-P4 failures from comments are excluded? [Clarity, Spec §Clarifications, Edge Cases]

## Consistency

- [x] CHK010 - Do the Clarifications (AST JSON equality, comments, product failures, offline) agree with FR-002, FR-008 and the Edge Cases? [Consistency]
- [x] CHK011 - Does the plan's planted bug hook agree with FR-007 (test only, no product path)? [Consistency, Plan §Design]

## Error and exit-code semantics

- [x] CHK012 - Is it stated that no exit code and no product behaviour changes? [Spec §FR-008]
- [x] CHK013 - Are the test pass/fail outputs defined? [Contract]

## Traceability

- [x] CHK014 - Does every acceptance scenario map to one of the two named tests? [Traceability, Spec §User Stories]
- [x] CHK015 - Is the committed evidence (sample counterexample path) named? [Traceability, Spec §User Story 2]

## Constraints

- [x] CHK016 - Are the Qt-free core and offline/0 USD constraints stated? [Constraints, Spec §FR-008]
- [x] CHK017 - Is determinism of the report required? [Constraints, Spec §SC-004]
- [x] CHK018 - Is it stated that committed evidence holds only fixture or generated MGL text (no private data)? [Constraints, Gap]
