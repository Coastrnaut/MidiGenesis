# Paid Answers Checklist: A paid answer counts as kept only once it was kept

**Purpose**: Requirements quality of the answer record, its truthfulness, its privacy and the notice
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This custom checklist is reviewer-owned. `[x]` means that the reviewer found the requirement well written; it does
not mean that the work is done.

## Requirement Completeness

- [x] CHK001 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, FR-002 gives `file` for the panel closed while MG-5231's file holds the answer) Is every way in which an answer can become safe or be let go assigned to exactly one stated way of the answer line? [Completeness, Spec §FR-002]
- [x] CHK002 Are requirements defined for answers whose song never gets a folder? [Completeness, Spec §FR-003, §FR-013]
- [x] CHK003 Is it specified which record the line goes to when the connection, song or settings changed meanwhile? [Completeness, Spec §FR-004]
- [x] CHK004 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, FR-005 lists open time, model, key label, cost or "cost unknown", stand-in) Is the content of the named line fully listed, including an unknown cost and a stand-in? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 Is "an answer arrived" defined for cut-off, refused, failed and cancelled calls? [Clarity, Spec §FR-001]
- [x] CHK006 (outside reader, `closeout/box-verdicts-g14.md` "Fourth batch: texts on ticks/g15": MET by FR-005's text 6b153944a8 at 771c8b7117, the held call is counted as unknown, as the code does) Is the difference between "no known outcome" and "answered, not kept" unambiguous for a reader of the notice? [Clarity, Spec §FR-005, Contract]
- [x] CHK007 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, FR-006) Is it clear at which moment "told" is recorded and when it is not? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK008 (outside reader, `closeout/box-verdicts-g14.md` "Fourth batch: texts on ticks/g15": MET at 771c8b7117, MG-4716's FR-004 read with its amendments/001.md (ruling 498) agrees with this spec's FR-005, FR-006 and FR-011) Do the rules for lost answers agree with MG-4716's rules that opening and dismissing write nothing about open calls? [Consistency, Spec §FR-006, §FR-007]
- [x] CHK009 Is the treatment of a shown but unsaved answer to a question consistent between the clarifications, the assumptions and the window's own words? [Consistency, Spec §Assumptions]
- [x] CHK010 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, FR-007 agrees with `resendRefusal`) Are the resend rules consistent for a call whose answer was lost? [Consistency, Spec §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK011 Is the safe direction stated for every failure (storing, saving, writing the line, a damaged line)? [Coverage, Spec §US3, §FR-010]
- [x] CHK012 Is the behaviour for records of earlier versions specified? [Coverage, Spec §FR-009]
- [x] CHK013 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, Edge cases) Are two answers of one press, two windows and more calls than the list shows addressed? [Edge Case, Spec §Edge Cases]

## Privacy and Money

- [x] CHK014 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, FR-008) Is what the record may and may not hold stated so that it can be checked by reading the file? [Measurability, Spec §FR-008, §SC-004]
- [x] CHK015 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, FR-007 names FR-016's settlement as the one exception) Is it stated that nothing is sent, booked, settled or closed by naming or marking? [Completeness, Spec §FR-007]
- [x] CHK016 (outside reader at 76b1bbfb8f, `closeout/box-verdicts-g14.md` fourth batch: MET, the clarification and the first Assumption) Is the decision not to store the text itself named with its reason and its owner? [Assumption, Spec §Assumptions]

## Acceptance Criteria and Dependencies

- [x] CHK017 Can each success criterion be measured from the record and the shown text alone? [Measurability, Spec §SC-001..004]
- [x] CHK018 Are the meeting points with MG-4716, MG-4776, MG-4610 and MG-4666 documented? [Dependency, Spec §Assumptions, Research R7]

## Notes

- `/speckit-implement` reads the state of these items but does not change it.
- 2026-12-28: CHK002, CHK003, CHK005, CHK009, CHK011, CHK012, CHK017 and CHK018 ticked by hand from the outside reading
  C:/GIT/MidiGenesis-tmp/closeout/converge-4803-g14.md §5 ("met"), whose cited text is unchanged since 9336aaa938. Left open
  although called met there, because their text changed after it (rulings 494, 495, 498 and S1): CHK004, CHK006, CHK007, CHK010,
  CHK013. Called not met: CHK001, CHK008, CHK014, CHK015, CHK016 (their texts were corrected in 460efd53ed; a reader judges again).
