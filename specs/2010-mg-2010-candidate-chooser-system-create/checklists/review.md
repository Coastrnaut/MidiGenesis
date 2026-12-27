# Requirements Review Checklist: MG-2010 Re-preview waiting work after an equivalent head move

**Purpose**: Unit tests for the requirements of the equivalent-head re-preview
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Is "equivalent head" defined by one objective comparison covering score, plan, constraints and locks? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK002 Are "both paths" named (undo or redo, restore) with an acceptance scenario each? [Completeness, Spec §US1 scenarios 1-2]
- [x] CHK003 Is the fate of the original candidate stated (kept as history, shown as replaced)? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 Is it clear which candidates qualify (waiting, undecided, stale, equivalent, not already replaced)? [Clarity, Spec §FR-002, §FR-006]
- [x] CHK005 Is it clear that building the inbox stores nothing and the re-preview is a separate action? [Clarity, Spec §FR-003, §Clarifications]

## Requirement Consistency

- [x] CHK006 Is the non-equivalent case consistent with the existing stale refusal and the person's replacement preview? [Consistency, Spec §FR-004, §US1 scenario 3]
- [x] CHK007 Are the success criteria consistent with the idempotence requirement? [Consistency, Spec §SC-002, §FR-006]

## Scenario and Edge Coverage

- [x] CHK008 Are a failed re-check, a read-only workspace and mock candidates covered? [Coverage, Spec §Edge Cases]
- [x] CHK009 Is the planted fault (re-preview skipped) tied to an observable failure? [Acceptance, Spec §US1 scenario 5]

## Non-Functional and Safety

- [x] CHK010 Is it stated that the system approves nothing, calls no provider and never resends? [Safety, Spec §FR-005]
- [x] CHK011 Are the studio wiring split and the no-metric rule stated? [Scope, Spec §Assumptions]

## Notes

- Reviewed against spec and plan: all items met. The plan's rebase re-check runs on the new head revision (the base is an older revision with equal content), so `rebaseCandidate` rebases rather than returning Unchanged; consistent with FR-002.
- `/speckit-implement` reads checklist state but does not modify markers.
