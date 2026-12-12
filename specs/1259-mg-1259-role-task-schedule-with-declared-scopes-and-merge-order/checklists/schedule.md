# Schedule Requirements Quality Checklist: Role-task schedule with declared scopes and merge order

**Purpose**: Unit tests for the requirements of MG-1259 (schedule validation, no-spend refusal, plan card)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are all fields of a schedule entry defined, including the meaning of an empty track list? [Completeness, Spec FR-001]
- [ ] CHK002 Is every refusal code listed with its trigger? [Completeness, Spec FR-002, FR-003, Edge Cases]
- [ ] CHK003 Is the content of the refusal message (roles, tracks, bars) specified? [Completeness, Spec FR-002]

## Requirement Clarity

- [ ] CHK004 Is "before any provider call" defined in terms of when job work starts? [Clarity, Spec FR-003]
- [ ] CHK005 Is the plan-card line format given exactly? [Clarity, Spec FR-005]
- [ ] CHK006 Is "merge position" defined as 1..n with no gaps or repeats? [Clarity, Edge Cases]

## Requirement Consistency

- [ ] CHK007 Is the refusal order consistent between Clarifications and data-model.md? [Consistency]
- [ ] CHK008 Do the spec and contract agree that declared scopes become the result scopes? [Consistency, Spec FR-004]

## Acceptance Criteria Quality

- [ ] CHK009 Is the AC-1 call count quantified (0) with a planted failure that spends calls? [Measurability, Spec SC-001, SC-003]
- [ ] CHK010 Is AC-2 "merge order shown" measurable from the card text? [Measurability, Spec US2]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are same-bars-different-tracks, empty schedule and out-of-scope results covered? [Coverage, Spec Edge Cases, US2]

## Non-Functional and Dependencies

- [ ] CHK012 Is the dependency on the MG-373 batch (and its unchanged contract) documented? [Dependency, Spec FR-004]
- [ ] CHK013 Is GUI display explicitly out of scope? [Scope, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
