# Latency Requirements Checklist: MG-2500 active-track edit timing

**Purpose**: Requirements quality for the active-track edit timing block and its test
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Are all reported fields (case, notes, active track, edits, warm-ups, active and full timings, reuse) listed? [Spec §FR-001, data-model.md]
- [x] CHK002 Is the number of warm-ups and measured edits for both the active-track and full rebuilds specified? [Spec §Clarifications]
- [x] CHK003 Is the failure behaviour (stress or scene error) specified? [Spec §Edge Cases]
- [x] CHK004 Is the way to switch the block off, and its effect on other blocks, specified? [Spec §FR-006]

## Requirement Clarity

- [x] CHK005 Is "huge score" tied to a named fixture with a note count? [Spec §US1, notes1m 1,000,000]
- [x] CHK006 Is "active track" defined (which track, which edit)? [Spec §Clarifications, lead track, pitch +1 folded]
- [x] CHK007 Are median and p95 defined by the same rule as the existing bench summaries? [plan.md §Design notes]

## Requirement Consistency

- [x] CHK008 Do the edit counts agree across spec scenarios, clarifications, data model and plan? [Spec §US1, data-model.md]
- [x] CHK009 Does the sanity bound (250 ms) match MG-430's and the existing one-shot check's bound? [Spec §US1 scenario 4]
- [x] CHK010 Is the relation to the existing large_song_path_check stated, with no change to it? [Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 Is the reuse count (6 of 7 on every edit) objectively checkable? [Spec §FR-003]
- [x] CHK012 Are timing assertions limited to optimised builds and labelled host-dependent? [Spec §US1 scenario 3-4, FR-005]
- [x] CHK013 Is a planted fault named that turns the test red? [Spec §SC-002]

## Non-Functional and Scope

- [x] CHK014 Is it stated that no metric, registry row, CHART input, stored song or existing report field changes? [Spec §FR-004]
- [x] CHK015 Is the test's serial running and timeout stated? [Spec §Clarifications, plan.md]

## Notes

- Reviewed against spec.md, plan.md, data-model.md and contracts/ on 2026-12-22; FR-006 and the failure edge case were added during review.
