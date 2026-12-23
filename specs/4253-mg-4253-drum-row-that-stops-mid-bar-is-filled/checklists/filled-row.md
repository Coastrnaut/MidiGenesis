# Filled Drum Row Checklist: MG-4253

**Purpose**: Judge whether the requirements for the filling, its warning and the unchanged parts are complete, clear and testable
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: The boxes belong to the reviewer. A ticked box means that the requirement is written well enough, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Is it defined which rows are filled and which are still refused? [Completeness, Spec §FR-001, §Edge Cases]
- [ ] CHK002 Is the source of the bar length named, also for patterns with their own metre and step size? [Completeness, Spec §FR-001]
- [ ] CHK003 Are all parts of the warning's text listed? [Completeness, Spec §FR-003, §FR-004]
- [ ] CHK004 Is every place named where the person finds the warning? [Completeness, Spec §FR-008 to §FR-010]
- [ ] CHK005 Is every way into the program that refuses charts for errors named? [Completeness, Spec §FR-006]
- [ ] CHK006 Are the documents that must describe the change named? [Completeness, Spec §FR-014]

## Requirement Clarity

- [ ] CHK007 Is "1 step over" defined so that a row of 33 steps has it and rows of 36 and 47 steps don't? [Clarity, Spec §FR-004, §Clarifications]
- [ ] CHK008 Is it clear what the filled row is compared with to decide "the same MIDI"? [Clarity, Spec §FR-002]
- [ ] CHK009 Is it clear when a check names a new version of its rules? [Clarity, Spec §FR-006]
- [ ] CHK010 Is "whole bars" given a tolerance for rounded step sizes? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK011 Do the texts for the index and the studio agree on what they count? [Consistency, Spec §FR-009, §FR-010]
- [ ] CHK012 Do "never holds a song" and "refused with `--strict-warnings`" apply to different places without a conflict? [Consistency, Spec §FR-007, §FR-008]
- [ ] CHK013 Do the requirements for joins agree with the general rule that such a row is accepted? [Consistency, Spec §FR-006, §FR-012]

## Acceptance Criteria Quality

- [ ] CHK014 Can equal MIDI, records and stored replies be measured byte for byte? [Measurability, Spec §SC-001, §SC-003, §FR-011]
- [ ] CHK015 Is each ledger acceptance point linked to a story or requirement? [Traceability, Spec §Coverage]

## Scenario Coverage

- [ ] CHK016 Are both dialects and all chart versions covered? [Coverage, Spec §FR-005]
- [ ] CHK017 Is the behaviour stated for songs archived before and after this feature when they are proved again? [Coverage, Spec §FR-013]
- [ ] CHK018 Is the behaviour stated for a cut inside a line with two readings? [Coverage, Spec §US4]
- [ ] CHK019 Is it stated what happens to songs that were held before this feature? [Coverage, Spec §Clarifications]
- [ ] CHK020 Is the studio's view defined for songs that are ready but not delivered? [Coverage, Spec §FR-010]

## Edge Case Coverage

- [ ] CHK021 Are several uneven rows in one song covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK022 Is a row covered whose extra steps are all rests? [Edge Case, Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK023 Is it stated that no provider is contacted and nothing is sent again? [Assumption, Spec §FR-015]
- [ ] CHK024 Is the other text format of the import placed outside the scope with a reason? [Assumption, Spec §Assumptions]
