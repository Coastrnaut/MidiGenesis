# Scoped Edit Report Requirements Checklist (MG-3022)

**Purpose**: Unit tests for the requirements of the scoped edit report
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Definitions

- [ ] CHK001 - Is "intended changed notes" defined from a stated source and split into added, removed and altered? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK002 - Is "actual changed notes" defined from the stored versions before and after? [Clarity, Spec §FR-002]
- [ ] CHK003 - Is "agree" defined (what is compared)? [Clarity, Clarifications]
- [ ] CHK004 - Is the order of every note list defined so the report is deterministic? [Gap]
- [ ] CHK005 - Is "altered" defined, including moves? [Clarity, Spec §Assumptions]

## Refusal proof

- [ ] CHK006 - Is "prior score kept" defined by measurable facts (head version and content hash equal)? [Measurability, Spec §FR-003]
- [ ] CHK007 - Is the case where the head cannot be read covered without claiming the score was kept? [Edge Case, Spec §Edge Cases]
- [ ] CHK008 - Are all refusal kinds in scope (outside scope, stale, lock, proposal state)? [Coverage, Spec §FR-003, US2]

## Commit-path invariance

- [ ] CHK009 - Is it required that the commit path, its rules and its refusal codes are unchanged? [Completeness, Spec §FR-004]
- [ ] CHK010 - Is it stated that the report is not stored and that nothing is retried, rebased or merged? [Completeness, Spec §Edge Cases, Clarifications]
- [ ] CHK011 - Is it stated that callers not asking for a report see no change? [Consistency, Spec §FR-005]

## Acceptance criteria

- [ ] CHK012 - Does each half of the sentence have a planted false report the oracle must reject? [Measurability, Spec §SC-003]
- [ ] CHK013 - Is the GUI part marked as a split? [Scope, Spec §FR-005]
