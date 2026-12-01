# Synchronization Requirements Quality Checklist: MG-366 Manual edit synchronization

**Purpose**: Reviewer-owned unit tests for the manual edit synchronization requirements.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement quality satisfied; items are left unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are all gestures that trigger a pass (edit, undo, redo, branch switch) listed? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is "pending candidate" defined precisely? [Completeness, Clarifications]
- [ ] CHK003 - Is the content of the pass summary enumerated? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 - Is it explicit which version a branch switch re-evaluates against? [Clarity, Clarifications]
- [ ] CHK005 - Is the division of work between task labelling and candidate rebasing clear? [Clarity, Clarifications]
- [ ] CHK006 - Is "cannot overwrite" tied to a concrete refusal (stale token)? [Clarity, Spec §FR-003, §FR-004]

## Requirement Consistency

- [ ] CHK007 - Are the guarantees consistent with the MG-327 bridge contract (no bridge change)? [Consistency, plan]
- [ ] CHK008 - Are records consistent with MG-364/MG-365 (no new record kinds)? [Consistency, data-model.md]

## Acceptance Criteria and Coverage

- [ ] CHK009 - Is "safe disjoint rebase" measurable (manual edit preserved after approval)? [Measurability, Spec §SC-002]
- [ ] CHK010 - Are refused gestures, undo to the base content, repeated gestures and failing rechecks covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 - Is idempotency per version and the read-only behaviour specified? [Coverage, Spec §FR-006]
- [ ] CHK012 - Is it explicit that passes never approve, dispatch or move branches? [Safety, Spec §FR-006]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
