# Saved Reply Checklist: The brief part says where it saved a reply that was not used

**Purpose**: Requirements quality of message and button: which replies, missing file, privacy, both routes, keyboard
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the requirement is well written. It says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is it defined which replies count as not used? [Completeness, Spec §Clarifications]
- [ ] CHK002 Are the exact sentences for saved, changed and not saved written down? [Completeness, Contract §Message]
- [ ] CHK003 Is it defined what is shown when one press brought several replies? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK004 Is "a file that is not there" tied to a moment? [Clarity, Spec §FR-004]
- [ ] CHK005 Is it clear that the button opens the folder and not the file? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK006 Do the end of the button in the clarification, the data model and the contract agree? [Consistency, Spec §Clarifications]
- [ ] CHK007 Is the sentence for a failed save compatible with MG-3939, which says that the text is still in the window? [Consistency, Contract §Message]

## Scenario and Edge Case Coverage

- [ ] CHK008 Are a failed call, a stopped call and a call without text covered separately? [Coverage, Spec §Story 1, §Story 2]
- [ ] CHK009 Is it defined what happens when only some of the replies were saved? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 Is a folder that vanished between message and button covered? [Edge Case, Spec §FR-008]

## Non-Functional Requirements

- [ ] CHK011 Is it said that the path stays out of the record of the run? [Privacy, Plan §Constraints]
- [ ] CHK012 Are keyboard and spoken name defined? [Accessibility, Spec §FR-008]

## Dependencies & Assumptions

- [ ] CHK013 Is it stated who saves the replies, for both ways to reach Claude? [Dependency, Spec §Assumptions]
- [ ] CHK014 Is the case of a song stored as one file answered? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
