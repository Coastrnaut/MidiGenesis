# Bar rule, version 3: requirements checklist (MG-4250)

**Purpose**: review whether the requirements about counting bars, what is still held and the version are complete and clear
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means that a reader who did not write the specification found the requirement good enough. It says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is every kind of line named that counts as written bars? [Completeness, Spec §FR-002]
- [ ] CHK002 Is it said where the bar length comes from for the song's metre, a pattern's own metre, a sum of metres and `unit=`? [Completeness, Spec §FR-003, §Edge Cases]
- [ ] CHK003 Are all three reasons for a hold (gap, step back, missing end) defined with their limits? [Completeness, Spec §FR-004 to §FR-006, Contract]

## Requirement Clarity

- [ ] CHK004 Is it clear when the same `BAR` line may stand twice, and what counts as "nothing between"? [Clarity, Spec §FR-005, §Edge Cases]
- [ ] CHK005 Is it clear how a line counts that doesn't fill whole bars, and why this differs from research's script? [Clarity, Spec §Clarifications, §Assumptions]
- [ ] CHK006 Are "cut", "held", "pattern" and "bar rule" explained for a new reader? [Clarity, Spec §Input]
- [ ] CHK007 Are the words of the notes and of the accepted join fixed? [Clarity, Contract]

## Requirement Consistency

- [ ] CHK008 Do User Story 1, scenario 1 (`BAR 4` after four counted bars) and FR-005 (step back) agree? [Consistency]
- [ ] CHK009 Do "every damaged song of today's tests stays held" and "holds a little less than the old one" fit together, and is the difference said openly? [Consistency, Spec §SC-002, §Assumptions]
- [ ] CHK010 Do the ledger's AC-1 to AC-4 each have a requirement and a measurable outcome? [Traceability]

## Scenario and Edge Case Coverage

- [ ] CHK011 Is it said what happens without a dialect, and when the pattern can't be read? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Are copied patterns, `BARS n` and songs in three or more pieces covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 Is it said what the rule can't notice? [Edge Case, Spec §Edge Cases, §FR-011]
- [ ] CHK014 Are records from before the change and songs that are held today covered? [Coverage, Spec §FR-009, §Out of Scope]

## Acceptance Criteria Quality

- [ ] CHK015 Can each success criterion be measured with made-up songs, and is the one that needs real songs marked as open? [Measurability, Spec §SC-001 to §SC-005]
- [ ] CHK016 Does the planted fault show that the tests of the damaged songs can fail? [Measurability, Spec §SC-003]

## Public page

- [ ] CHK017 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-011]

## Notes

- 17 items. `/speckit-implement` reads the state of the boxes and doesn't change them.
