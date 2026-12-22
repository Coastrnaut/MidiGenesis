# Report Fidelity Checklist: Score export keeps or reports every key change (MG-3920)

**Purpose**: Requirements quality of the key-change report items and the unchanged-bytes rule
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are both silent cases (replaced in the same bar, same signature) each given their own requirement? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Is the tick that each new report item carries specified? [Completeness, Spec §FR-001]
- [ ] CHK003 Is the track named by the items specified? [Completeness, Spec §Clarifications]
- [ ] CHK004 Are tempo changes, doubled notes and note lengths covered by a keep requirement, not only key changes? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK005 Is "replaced by a later change" defined precisely enough to tell which of two same-bar changes is reported? [Clarity, Spec §FR-001]
- [ ] CHK006 Is "same signature" defined against a stated reference (the bar before)? [Clarity, Spec §FR-002]
- [ ] CHK007 Is the detail text of each item given exactly, with the bar numbering (1-based) stated? [Clarity, Spec §FR-001, data-model]

## Requirement Consistency

- [ ] CHK008 Do the new items stay consistent with the existing after-the-last-measure key items (no second item for one change)? [Consistency, Spec §Edge Cases]
- [ ] CHK009 Is "score bytes unchanged" consistent with every scenario, including the one that adds report items? [Consistency, Spec §FR-004, Scenario 4]

## Acceptance Criteria Quality

- [ ] CHK010 Is SC-001's "100%" measured over a named song (the planted song) rather than any song? [Measurability, Spec §SC-001]
- [ ] CHK011 Is the planted fault named and its expected outcome stated? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are three or more changes in one bar addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Is a change at the first bar addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is a song whose parts are all percussion addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 Is a change that restates the key in force addressed? [Edge Case, Spec §Clarifications]

## Dependencies and Assumptions

- [ ] CHK016 Is the assumption that no committed golden holds such a score stated, with a re-check named? [Assumption, Spec §Assumptions]
- [ ] CHK017 Is the shared file with the sibling parts (MG-3916, MG-3917) noted? [Dependency, Spec §Assumptions]
- [ ] CHK018 Is the offline, no-spend rule for the test stated? [Non-Functional, Spec §FR-005]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
