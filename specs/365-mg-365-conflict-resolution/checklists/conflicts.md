# Conflict Requirements Quality Checklist: MG-365 Conflict resolution

**Purpose**: Reviewer-owned unit tests for the conflict and rebase requirements.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement quality satisfied; items are left unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all conflict kinds (write, id, read, lock, constraint, plan, track, failed recheck) enumerated? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is the rebase procedure (same patch by stable ids, all checks rerun on the current version) fully specified? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the contents of conflict and rebase records specified? [Completeness, data-model.md]

## Requirement Clarity

- [x] CHK004 - Is the granularity of write overlap (track and bar) stated? [Clarity, Clarifications]
- [x] CHK005 - Is "staged for review" defined in terms of what the person sees and what is not done? [Clarity, Spec §FR-004]
- [x] CHK006 - Is the reads source for a proposal without a task read set defined? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK007 - Is the concurrent-proposal decision vocabulary consistent with the MG-206 merge (first wins)? [Consistency, Spec §FR-005]
- [x] CHK008 - Are rebase rules consistent with the no-automatic-merge rule of autocreator section 5? [Consistency, Assumptions]
- [x] CHK009 - Is the relation to MG-364 stale labels (original keeps its label) unambiguous? [Consistency, Clarifications]

## Acceptance Criteria and Coverage

- [x] CHK010 - Is each conflict kind covered by a measurable acceptance scenario? [Measurability, Spec §SC-001]
- [x] CHK011 - Is "approving a rebased candidate preserves the intervening change" measurable? [Measurability, Spec §SC-002]
- [x] CHK012 - Are unchanged heads, renamed tracks, read-only workspaces and repeated rebases covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is it explicit that approval stays the person's compare-and-commit with the right base token? [Human control, Spec §FR-007]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; layered ingestion with whole-run quarantine, hash-verified candidate records, read-set invalidation, rebase-or-conflict and edit sync cross-checked against tests.
