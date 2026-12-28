# Money guard Checklist: Files that guard money or an approval are never guessed

**Purpose**: Check that the requirements protect the person's limits and approvals, and that the ways out are clear
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to the reviewer. `[x]` means that the requirement is well written, not that the work is done.

## Requirement Completeness

- [x] CHK001 Are all guarded files of this feature listed, and those that belong to other ids named? [Completeness, Spec §Background, §Assumptions]
- [x] CHK002 Are the records that show an earlier use listed for each file that can be "gone"? [Completeness, Spec §FR-005, §FR-007]
- [x] CHK003 Is a way out specified for every refusal? [Completeness, Spec §FR-003, §Owner texts]
- [x] CHK004 Is it specified what a decision records, and when? [Completeness, Spec §FR-004, §Key Entities]

## Requirement Clarity

- [x] CHK005 Are the four states defined so that no file fits two of them? [Clarity, Spec §FR-001]
- [x] CHK006 Is it clear how much a new cost record starts with? [Clarity, Spec §FR-008]
- [x] CHK007 Is "counts once for each request" clear for a damaged line whose request another line names? [Clarity, Spec §FR-009]
- [x] CHK008 Do the texts say plainly what the person loses by starting anew? [Clarity, Spec §Owner texts W1, W3, W6]

## Requirement Consistency

- [x] CHK009 Do FR-009 and the edge case about a torn last line agree? [Consistency, Spec §FR-009, §Edge Cases]
- [x] CHK010 Do FR-019 and FR-020 agree about a start line whose song has no folder and about a lost `events.log`? [Consistency, Spec §FR-019, §FR-020]
- [x] CHK011 Does FR-005 agree with MG-4793, where renaming the file was a way to start anew? [Consistency, Spec §FR-005, §Owner texts W1]
- [x] CHK012 Do FR-013 and FR-014 agree about what a new approval covers? [Consistency, Spec §FR-013, §FR-014]

## Acceptance Criteria Quality

- [x] CHK013 Can SC-001 and SC-002 be measured without knowing the code? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK014 Is a plant named for each rule that guards money or an approval? [Measurability, Spec §FR-001 to §FR-021]

## Scenario and Edge Case Coverage

- [x] CHK015 Is the first start protected from a false refusal? [Coverage, Spec §US1 scenario 5, §Edge Cases]
- [x] CHK016 Are the cases with a second program specified? [Coverage, Spec §US1 scenario 4, §US2 scenario 3, §Clarifications]
- [x] CHK017 Is it specified what happens when the decision or the kept file cannot be written? [Edge Case, Spec §Edge Cases]
- [x] CHK018 Is it stated what is not protected (all records gone together, an older installed version)? [Coverage, Spec §Edge Cases, §Assumptions]

## Privacy

- [x] CHK019 Is it specified that no song text and no key is shown or recorded? [Privacy, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of this list but does not change it.
- 2026-12-26: 17 ticks come from the outside reading C:/GIT/MidiGenesis-tmp/judge-4833-g9.md, section 4, of c374a0c594. After it only
  plant names came into the requirements that these items ask about. CHK010 (new wording) and CHK014 (new plants) are
  ticked from the second reading in the same report ("Second reading", section 4), of 277d3cae60.
