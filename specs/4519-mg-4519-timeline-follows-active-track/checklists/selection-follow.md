# Selection follow Checklist: Timeline and inspector follow the active track

**Purpose**: Requirements-quality review: which moves follow, the selection rule, song open, the second window, the plants
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/follow-roll-track.md)

**Ownership**: reviewer-owned. `[x]` means an outside reader judged the item met; the author ticks none (lead's instruction).

## Requirement Completeness

- [x] CHK001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d) - Is every way of changing a roll's track listed and placed as "follows" or "keeps its own rule" (Alt+Up/Down, Alt+Left/Right, finding, Tracks panel, timelines, song open, other paths that set the roll's track)? [Completeness, Spec §FR-001, §FR-005, §FR-006, Contract §3]
- [x] CHK002 - Are all three places that must agree (timeline mark, Tracks panel row, inspector fields and buttons) named for both rolls? [Completeness, Spec §FR-002]
- [x] CHK003 - Is every inspector action that acts on "the track" named (Set instrument, Rename, Lock, and any other track field)? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 - Is the selection rule stated as a complete table (none, selected, unselected, the same track)? [Clarity, Spec §FR-003, §FR-004, data-model]
- [x] CHK005 - Is "before the next event" defined well enough for a test to read all three places? [Clarity, Clarifications]
- [x] CHK006 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d) - Is "the roll's own rule" for selected notes referenced to a place where that rule is written? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK007 - Do US2 AS3 (moving from a two-track selection to a third track selects only it) and FR-003 agree? [Consistency]
- [x] CHK008 - Do the song-open rule (FR-006) and the existing default of the layered roll's active track agree, without the default selecting a track? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK009 - Are program numbers in the worked example and in the test stated with one counting base? [Measurability, Spec Background, Plan Testing]
- [x] CHK010 - Does each of the three plants name the scenario it turns red? [Measurability, Spec §FR-009]

## Scenario and Edge Case Coverage

- [x] CHK011 - Is a move onto a locked track covered? [Edge Case, Spec Edge Cases]
- [x] CHK012 - Is the active track removed by an edit covered? [Edge Case, Clarifications]
- [x] CHK013 - Is a move while notes of the old track are selected covered for the inspector's table? [Coverage, Spec §FR-004, Edge Cases]
- [x] CHK014 - Is the second editor window's move covered for both the shared selection and the main timeline? [Coverage, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK015 - Is the order with MG-4489 stated, and what MG-4489's test must show with this change taken out? [Dependency, Spec Edge Cases]
- [x] CHK016 - Is the boundary with MG-4986 (commands that read the single-track roll's track) stated? [Dependency, Gap]

## Notes

- `/speckit-implement` reads this file's state; it does not change the markers.
- CHK002 to CHK005, CHK007, CHK008 and CHK010 to CHK016 ticked by hand from the outside reader's `closeout/boxes-gate12.md`
  (read at 6ce317f03b). The reader's remark on CHK012: covered, but the roll doesn't go to "no track", and the removed track
  does leave the selection. CHK001, CHK006 and CHK009 stay open (not met).
- CHK009 ticked by hand from the outside reader's `closeout/converge-small-g14.md` (read at df291d4928). The text for CHK001 and CHK006
  was written after that reading, so both wait for a reader.
