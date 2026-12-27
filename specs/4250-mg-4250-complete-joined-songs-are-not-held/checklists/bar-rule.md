# Bar rule, version 3: requirements checklist (MG-4250)

**Purpose**: review whether the requirements about counting bars, what is still held and the version are complete and clear
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means that a reader who did not write the specification found the requirement good enough. It says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is every kind of line named that counts as written bars? [Completeness, Spec §FR-002] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-002: M, G, S, N, A, drum lines.)
- [x] CHK002 Is it said where the bar length comes from for the song's metre, a pattern's own metre, a sum of metres and `unit=`? [Completeness, Spec §FR-003, §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-003, edge case 1 (METRE, metre=, sum, unit=).)
- [x] CHK003 Are all three reasons for a hold (gap, step back, missing end) defined with their limits? [Completeness, Spec §FR-004 to §FR-006, Contract] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-004 to FR-006; contract table.)

## Requirement Clarity

- [x] CHK004 Is it clear when the same `BAR` line may stand twice, and what counts as "nothing between"? [Clarity, Spec §FR-005, §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-013 and contract "Twice". Small difference in the code: factory_join.cpp, branch `word == "BARS"`, does not clear `empty`, so `BAR 3`, `BARS 4`, `BAR 3` counts as "nothing between", which FR-013 (only blank lines and) -> still right on second look, reader GG F8 at cf382a83ee, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: factory_join.cpp:433-435 clears empty at a BARS line
- [x] CHK005 Is it clear how a line counts that doesn't fill whole bars, and why this differs from research's script? [Clarity, Spec §Clarifications, §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Clarification 2, Assumption 1.)
- [x] CHK006 Are "cut", "held", "pattern" and "bar rule" explained for a new reader? [Clarity, Spec §Input] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK007 Are the words of the notes and of the accepted join fixed? [Clarity, Contract] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Contract.)

## Requirement Consistency

- [x] CHK008 Do User Story 1, scenario 1 (`BAR 4` after four counted bars) and FR-005 (step back) agree? [Consistency] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: BAR 4 is not above the counted bars and is above the last BAR number.)
- [x] CHK009 Do "every damaged song of today's tests stays held" and "holds a little less than the old one" fit together, and is the difference said openly? [Consistency, Spec §SC-002, §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: SC-002 speaks of today's tests; the Assumptions give 53 of 61 openly and name the one test that turns round.)
- [x] CHK010 Do the ledger's AC-1 to AC-4 each have a requirement and a measurable outcome? [Traceability] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: AC-1: FR-001 to FR-005, SC-006; AC-2: SC-001 to SC-003; AC-3: SC-005; AC-4: FR-008, FR-009, FR-016, SC-004.)

## Scenario and Edge Case Coverage

- [x] CHK011 Is it said what happens without a dialect, and when the pattern can't be read? [Coverage, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK012 Are copied patterns, `BARS n` and songs in three or more pieces covered? [Coverage, Spec §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK013 Is it said what the rule can't notice? [Edge Case, Spec §Edge Cases, §FR-011] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: Edge cases; the guide says the same.)
- [x] CHK014 Are records from before the change and songs that are held today covered? [Coverage, Spec §FR-009, §Out of Scope] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Acceptance Criteria Quality

- [x] CHK015 Can each success criterion be measured with made-up songs, and is the one that needs real songs marked as open? [Measurability, Spec §SC-001 to §SC-005] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: SC-005 is marked as open.)
- [x] CHK016 Does the planted fault show that the tests of the damaged songs can fail? [Measurability, Spec §SC-003] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: T007, T015, T018, T025, T028.)

## Public page

- [x] CHK017 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-011] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: docs/cli/README.md:1034-1048, 1088-1097, 1156-1159. True of the code (version 3, readers, finished line, what the rule misses).)

## Notes

- 17 items. `/speckit-implement` reads the state of the boxes and doesn't change them.
