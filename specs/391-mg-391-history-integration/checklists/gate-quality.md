# History Gate Requirements Quality Checklist: MG-391 History integration

**Purpose**: Reviewer-owned unit tests for the MG-391 gate requirements (no history loss, stale approval, lock bypass,
restart, archive, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation
is complete. `/speckit-implement` reads these markers but never changes them.

## Completeness and Clarity

- [ ] CHK001 - Are all phase operations listed for the gate (branch, diff, merge, undo, restore, promotion, cleanup, restart, archive)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is "no history loss" defined with its single exception (explicitly removed candidates)? [Clarity, Spec §Clarifications]
- [ ] CHK003 - Is "stale approval" defined for every commit path? [Clarity, Spec §FR-003]
- [ ] CHK004 - Is "lock bypass" defined for every non-lock path? [Clarity, Spec §FR-004]

## Measurability and Coverage

- [ ] CHK005 - Are seed and step counts stated so the gate is reproducible? [Measurability, Spec §SC-001]
- [ ] CHK006 - Are restart equality criteria (heads, undo state, names, history) explicit? [Measurability, Spec §FR-005]
- [ ] CHK007 - Are conflict and no-ancestor merge outcomes covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK008 - Is restart between staging and committing covered? [Recovery, Spec §Edge Cases]
- [ ] CHK009 - Is comparison correctness (self-diff empty, parent/child reflects change) stated? [Coverage, Spec §FR-006]

## Honesty and Constraints

- [ ] CHK010 - Is it stated that the gate is automated evidence only (no human study)? [Honesty, Spec §Non-goals]
- [ ] CHK011 - Are the expected refusal codes listed? [Completeness, Spec §Error states]

## Notes

- Generated 2026-12-01 by the feature agent; all items left unchecked for the lead's review.
