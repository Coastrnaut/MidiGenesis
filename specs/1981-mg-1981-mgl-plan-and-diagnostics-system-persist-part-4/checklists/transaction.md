# Transaction Requirements Quality Checklist: MG-1981

**Purpose**: Validate that the program-change rewrite is specified completely and unambiguously
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the choice of the new instrument (role used, catalogue, tie rule) fully specified? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 - Is the behaviour defined when no catalogue instrument has the new program? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is it specified how the track keeps its role when INSTRUMENT is removed? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK004 - Is "proposal" bounded to transactions, with hand edits explicitly out of scope? [Clarity, Assumptions, Clarifications]
- [ ] CHK005 - Is "review resolves the track by the new name" stated as an observable result (source `plan`)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK006 - Are the all-or-nothing and undo rules consistent with the existing transaction contract? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [ ] CHK007 - Do the success criteria state the never-the-old-name outcome as measurable? [Measurability, Spec §SC-001]
- [ ] CHK008 - Is the expected change to existing tests (plan diff path) named? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK009 - Are the no-op cases (same program, no INSTRUMENT) specified? [Edge Case, Spec §FR-005]
- [ ] CHK010 - Are locked tracks and drum tracks addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional and Dependencies

- [ ] CHK011 - Are the Qt-free, deterministic and no-grammar-change constraints stated? [Constraint, Spec §FR-006]
- [ ] CHK012 - Is the dependence on the review's existing resolution order documented? [Dependency, Spec §Assumptions]
