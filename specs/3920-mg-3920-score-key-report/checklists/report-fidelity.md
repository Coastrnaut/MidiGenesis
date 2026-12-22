# Report Fidelity Checklist: Score export keeps or reports every key change (MG-3920)

**Purpose**: Requirements quality of the key-change report items and the unchanged-bytes rule
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are both silent cases (replaced in the same bar, same signature) each given their own requirement? [Completeness, Spec §FR-001, §FR-002] — FR-001 (replaced) and FR-002 (same signature) are separate.
- [x] CHK002 Is the tick that each new report item carries specified? [Completeness, Spec §FR-001] — FR-001 says 'at the bar's tick'; data-model gives the bar's start for both cases.
- [x] CHK003 Is the track named by the items specified? [Completeness, Spec §Clarifications] — Clarifications: track -1, a key belongs to the song.
- [x] CHK004 Are tempo changes, doubled notes and note lengths covered by a keep requirement, not only key changes? [Completeness, Spec §FR-003] — FR-003 keeps tempos, doubled notes and lengths; Scenario 3 tests them.

## Requirement Clarity

- [x] CHK005 Is "replaced by a later change" defined precisely enough to tell which of two same-bar changes is reported? [Clarity, Spec §FR-001] — FR-001 plus research.md: a later entry of the song's key list with the same bar; the last one is shown.
- [x] CHK006 Is "same signature" defined against a stated reference (the bar before)? [Clarity, Spec §FR-002] — FR-002: 'equals the bar before'; research.md: the written key element is compared.
- [x] CHK007 Is the detail text of each item given exactly, with the bar numbering (1-based) stated? [Clarity, Spec §FR-001, data-model] — FR-001/FR-002 quote the text; data-model.md gives the full detail and '1-based bar'.

## Requirement Consistency

- [x] CHK008 Do the new items stay consistent with the existing after-the-last-measure key items (no second item for one change)? [Consistency, Spec §Edge Cases] — Edge Cases: changes after the last measure keep their existing item and get no second one.
- [x] CHK009 Is "score bytes unchanged" consistent with every scenario, including the one that adds report items? [Consistency, Spec §FR-004, Scenario 4] — FR-004 and Scenario 4 agree: report items only, score bytes unchanged in every scenario.

## Acceptance Criteria Quality

- [x] CHK010 Is SC-001's "100%" measured over a named song (the planted song) rather than any song? [Measurability, Spec §SC-001] — SC-001 names 'the planted song'.
- [x] CHK011 Is the planted fault named and its expected outcome stated? [Measurability, Spec §SC-002] — SC-002 names silent-key and says it is refused.

## Scenario and Edge Case Coverage

- [x] CHK012 Are three or more changes in one bar addressed? [Edge Case, Spec §Edge Cases] — Edge Cases: three changes in one bar, the first two reported.
- [x] CHK013 Is a change at the first bar addressed? [Edge Case, Spec §Edge Cases] — Edge Cases: a change at bar 1 is always written.
- [x] CHK014 Is a song whose parts are all percussion addressed? [Edge Case, Spec §Edge Cases] — Edge Cases (added in this review): an all-percussion song is out of scope, unchanged from today.
- [x] CHK015 Is a change that restates the key in force addressed? [Edge Case, Spec §Clarifications] — Clarifications and Edge Cases: reported as changed.

## Dependencies and Assumptions

- [x] CHK016 Is the assumption that no committed golden holds such a score stated, with a re-check named? [Assumption, Spec §Assumptions] — Assumptions: re-checked in tasks T001.
- [x] CHK017 Is the shared file with the sibling parts (MG-3916, MG-3917) noted? [Dependency, Spec §Assumptions] — Assumptions: MG-3916 and MG-3917 share the file, run after this part.
- [x] CHK018 Is the offline, no-spend rule for the test stated? [Non-Functional, Spec §FR-005] — FR-005: no provider call and no spend.

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
