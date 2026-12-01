# Memory Budget Requirements Quality Checklist: MG-548

**Purpose**: Unit tests for the memory-budget requirements (reviewer, before merge)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` = reviewer judged the requirement quality satisfied. Generated unchecked.

## Requirement Completeness

- [x] CHK001 - Are both caps given defaults, minimums, maximums and units? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the behaviour when one song copy exceeds the history cap specified? [Edge Case, Spec Edge Cases]
- [x] CHK003 - Is the behaviour for a render larger than the audio cap specified, including what the person is told? [Completeness, Spec US3]
- [x] CHK004 - Are all measured memory kinds of the feature title (score snapshots, caches, revision blobs, audio) mapped to report rows? [Coverage, Spec US4]

## Requirement Clarity

- [x] CHK005 - Is "measured memory" defined (private bytes, peak working set) and distinguished from the estimate? [Clarity, Spec Clarifications]
- [x] CHK006 - Is "no O(notes*revisions) copies" made testable as a slope criterion? [Measurability, Spec §SC-002]
- [x] CHK007 - Is the scope of the undo cap (legacy only, not the workspace) explicit? [Clarity, Spec Clarifications]

## Requirement Consistency

- [x] CHK008 - Are settings keys, units and fallback behaviour consistent between FR-004 and the clarifications? [Consistency]
- [x] CHK009 - Is the constant two-copy head (shown + stored) consistent with "no unnecessary copies"? [Consistency, Spec Clarifications]

## Acceptance Criteria Quality

- [x] CHK010 - Is the estimate accuracy bound (factor 2) stated for which songs? [Measurability, Spec §SC-004]
- [x] CHK011 - Is "0 violations" of the history cap defined over a concrete edit sequence? [Measurability, Spec §SC-001]

## Non-Functional / Dependencies

- [x] CHK012 - Is the Qt-free constraint stated for budget, estimate and history cap? [Spec §NFR-001]
- [x] CHK013 - Is host-dependence of measurements (load, allocator slack) acknowledged? [Assumption, Spec Assumptions]
- [x] CHK014 - Are accessibility needs of the notices (plain text, non-modal) specified? [Gap, Accessibility]
- [x] CHK015 - Is it stated that no workspace data or history is pruned by any cap? [Durability, Spec Non-goals]

## Traceability

- [x] CHK016 - Does every report row kind in contracts/memory-report.md trace to a user story or requirement? [Traceability, Spec §FR-006]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured on a loaded host with labels; misses reported as misses; the 1M .mgproj import failure is a recorded defect (fix in progress)
