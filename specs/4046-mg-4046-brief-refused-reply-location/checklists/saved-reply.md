# Saved Reply Checklist: The brief part says where it saved a reply that was not used

**Purpose**: Requirements quality of message and button: which replies, missing file, privacy, both routes, keyboard
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the requirement is well written. It says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is it defined which replies count as not used? [Completeness, Spec §Clarifications]
  - First answer: nothing can be applied after the send, with the four kinds listed.
- [x] CHK002 Are the exact sentences for saved, changed and not saved written down? [Completeness, Contract §Message]
  - Three sentences.
- [x] CHK003 Is it defined what is shown when one press brought several replies? [Completeness, Spec §FR-002]
  - The last in the message, all in the result text.

## Requirement Clarity

- [x] CHK004 Is "a file that is not there" tied to a moment? [Clarity, Spec §FR-004]
  - "At that moment", when the message is made; the button looks again.
- [x] CHK005 Is it clear that the button opens the folder and not the file? [Clarity, Spec §FR-003]
  - FR-003 forbids to open the file; the third answer gives the reason.

## Requirement Consistency

- [x] CHK006 Do the end of the button in the clarification, the data model and the contract agree? [Consistency, Spec §Clarifications]
  - All three: until the next send starts.
- [x] CHK007 Is the sentence for a failed save compatible with MG-3939, which says that the text is still in the window? [Consistency, Contract §Message]
  - MG-3939 speaks of its own window, which keeps the text. Here the text is not kept, so the short sentence is the true one.

## Scenario and Edge Case Coverage

- [x] CHK008 Are a failed call, a stopped call and a call without text covered separately? [Coverage, Spec §Story 1, §Story 2]
  - Story 1.4 for failed and stopped with text, story 2.2 without text.
- [x] CHK009 Is it defined what happens when only some of the replies were saved? [Edge Case, Spec §Edge Cases]
  - Fourth edge case: one line for each.
- [x] CHK010 Is a folder that vanished between message and button covered? [Edge Case, Spec §FR-008]
  - FR-008 and story 2.3.

## Non-Functional Requirements

- [x] CHK011 Is it said that the path stays out of the record of the run? [Privacy, Plan §Constraints]
  - It was only in the plan. Judging this item showed that the spec has to ask for it: added to FR-003.
- [x] CHK012 Are keyboard and spoken name defined? [Accessibility, Spec §FR-008]
  - FR-008, with name and keys in the contract.

## Dependencies & Assumptions

- [x] CHK013 Is it stated who saves the replies, for both ways to reach Claude? [Dependency, Spec §Assumptions]
  - First assumption: MG-3588 and MG-3939; this feature saves nothing itself.
- [x] CHK014 Is the case of a song stored as one file answered? [Assumption, Spec §Assumptions]
  - Second assumption: the brief part is then in the window for a new song.

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
