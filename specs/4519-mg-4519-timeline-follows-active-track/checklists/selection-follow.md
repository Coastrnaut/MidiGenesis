# Selection follow Checklist: Timeline and inspector follow the active track

**Purpose**: Requirements-quality review: which moves follow, the selection rule, song open, the second window, the plants
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/follow-roll-track.md)

**Ownership**: reviewer-owned. `[x]` means an outside reader judged the item met; the author ticks none (lead's instruction).

## Requirement Completeness

- [ ] CHK001 - Is every way of changing a roll's track listed and placed as "follows" or "keeps its own rule" (Alt+Up/Down, Alt+Left/Right, finding, Tracks panel, timelines, song open, other paths that set the roll's track)? [Completeness, Spec §FR-001, §FR-005, §FR-006, Contract §3]
- [ ] CHK002 - Are all three places that must agree (timeline mark, Tracks panel row, inspector fields and buttons) named for both rolls? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is every inspector action that acts on "the track" named (Set instrument, Rename, Lock, and any other track field)? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK004 - Is the selection rule stated as a complete table (none, selected, unselected, the same track)? [Clarity, Spec §FR-003, §FR-004, data-model]
- [ ] CHK005 - Is "before the next event" defined well enough for a test to read all three places? [Clarity, Clarifications]
- [ ] CHK006 - Is "the roll's own rule" for selected notes referenced to a place where that rule is written? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK007 - Do US2 AS3 (moving from a two-track selection to a third track selects only it) and FR-003 agree? [Consistency]
- [ ] CHK008 - Do the song-open rule (FR-006) and the existing default of the layered roll's active track agree, without the default selecting a track? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK009 - Are program numbers in the worked example and in the test stated with one counting base? [Measurability, Spec Background, Plan Testing]
- [ ] CHK010 - Does each of the three plants name the scenario it turns red? [Measurability, Spec §FR-009]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Is a move onto a locked track covered? [Edge Case, Spec Edge Cases]
- [ ] CHK012 - Is the active track removed by an edit covered? [Edge Case, Clarifications]
- [ ] CHK013 - Is a move while notes of the old track are selected covered for the inspector's table? [Coverage, Spec §FR-004, Edge Cases]
- [ ] CHK014 - Is the second editor window's move covered for both the shared selection and the main timeline? [Coverage, Spec §FR-007]

## Dependencies and Assumptions

- [ ] CHK015 - Is the order with MG-4489 stated, and what MG-4489's test must show with this change taken out? [Dependency, Spec Edge Cases]
- [ ] CHK016 - Is the boundary with MG-4986 (commands that read the single-track roll's track) stated? [Dependency, Gap]

## Notes

- `/speckit-implement` reads this file's state; it does not change the markers.
