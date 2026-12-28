# Paid Answers Checklist: A paid answer counts as kept only once it was kept

**Purpose**: Requirements quality of the answer record, its truthfulness, its privacy and the notice
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This custom checklist is reviewer-owned. `[x]` means that the reviewer found the requirement well written; it does
not mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Is every way in which an answer can become safe or be let go assigned to exactly one stated way of the answer line? [Completeness, Spec §FR-002]
- [x] CHK002 Are requirements defined for answers whose song never gets a folder? [Completeness, Spec §FR-003, §FR-013]
- [x] CHK003 Is it specified which record the line goes to when the connection, song or settings changed meanwhile? [Completeness, Spec §FR-004]
- [ ] CHK004 Is the content of the named line fully listed, including an unknown cost and a stand-in? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 Is "an answer arrived" defined for cut-off, refused, failed and cancelled calls? [Clarity, Spec §FR-001]
- [ ] CHK006 Is the difference between "no known outcome" and "answered, not kept" unambiguous for a reader of the notice? [Clarity, Spec §FR-005, Contract]
- [ ] CHK007 Is it clear at which moment "told" is recorded and when it is not? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK008 Do the rules for lost answers agree with MG-4716's rules that opening and dismissing write nothing about open calls? [Consistency, Spec §FR-006, §FR-007]
- [x] CHK009 Is the treatment of a shown but unsaved answer to a question consistent between the clarifications, the assumptions and the window's own words? [Consistency, Spec §Assumptions]
- [ ] CHK010 Are the resend rules consistent for a call whose answer was lost? [Consistency, Spec §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK011 Is the safe direction stated for every failure (storing, saving, writing the line, a damaged line)? [Coverage, Spec §US3, §FR-010]
- [x] CHK012 Is the behaviour for records of earlier versions specified? [Coverage, Spec §FR-009]
- [ ] CHK013 Are two answers of one press, two windows and more calls than the list shows addressed? [Edge Case, Spec §Edge Cases]

## Privacy and Money

- [ ] CHK014 Is what the record may and may not hold stated so that it can be checked by reading the file? [Measurability, Spec §FR-008, §SC-004]
- [ ] CHK015 Is it stated that nothing is sent, booked, settled or closed by naming or marking? [Completeness, Spec §FR-007]
- [ ] CHK016 Is the decision not to store the text itself named with its reason and its owner? [Assumption, Spec §Assumptions]

## Acceptance Criteria and Dependencies

- [x] CHK017 Can each success criterion be measured from the record and the shown text alone? [Measurability, Spec §SC-001..004]
- [x] CHK018 Are the meeting points with MG-4716, MG-4776, MG-4610 and MG-4666 documented? [Dependency, Spec §Assumptions, Research R7]

## Notes

- `/speckit-implement` reads the state of these items but does not change it.
- 2026-12-28: CHK002, CHK003, CHK005, CHK009, CHK011, CHK012, CHK017 and CHK018 ticked by hand from the outside reading
  C:/GIT/MidiGenesis-tmp/closeout/converge-4803-g14.md §5 ("met"), whose cited text is unchanged since 9336aaa938. Left open
  although called met there, because their text changed after it (rulings 494, 495, 498 and S1): CHK004, CHK006, CHK007, CHK010,
  CHK013. Called not met: CHK001, CHK008, CHK014, CHK015, CHK016 (their texts were corrected in 460efd53ed; a reader judges again).
