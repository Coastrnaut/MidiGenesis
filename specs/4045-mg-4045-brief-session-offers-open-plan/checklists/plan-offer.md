# Plan Offer Checklist: A refused brief session offers the plan of the open song

**Purpose**: Requirements quality of the offer: what counts as the plan, no action without a choice, its end, texts, keyboard
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the requirement is well written. It says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is it defined which text is the plan of the open song? [Completeness, Spec §Clarifications]
  - First answer: text of the plan panel, same track names, every lock kept.
- [x] CHK002 Are all texts of the offer and of its end written down? [Completeness, Contract §Text]
  - Four texts: with an offer, without, song changed, plan text changed.
- [x] CHK003 Is it stated which settings the started session uses, and which of the brief are left out? [Completeness, Spec §Clarifications]
  - Third answer: settings of the panel; genre and duration are not used, and the description of the button says so.

## Requirement Clarity

- [x] CHK004 Is "without a choice" made countable? [Clarity, Spec §SC-002]
  - 0 requests, 0 questions, the song byte for byte the same.
- [x] CHK005 Is the length of the shown title defined, and the case without a title? [Clarity, Spec §Edge Cases]
  - 40 characters and "..."; "untitled".

## Requirement Consistency

- [x] CHK006 Does the text without an offer agree with MG-3947 word for word? [Consistency, Spec §FR-004]
  - FR-004 asks for it, and the contract repeats the sentence of session-locks.md.
- [x] CHK007 Do the ends of the offer agree between the clarification, FR-005, the data model and the contract? [Consistency, Spec §FR-005]
  - All four name a start, a changed song (another song is one) and a changed plan text at the button.
- [x] CHK008 Is it consistent that the button asks for consent while the offer asks nothing? [Consistency, Spec §FR-002, §FR-003]
  - FR-002 is about showing the offer, FR-003 about using it; story 1.3 names the question.

## Scenario and Edge Case Coverage

- [x] CHK009 Are all cases without a usable plan listed? [Coverage, Spec §SC-003]
  - Four: none, no plan text, plan of another song, plan that the lock refuses. An added track and unreadable region locks are edge cases of the last two.
- [x] CHK010 Is a plan defined that fits the song by its locks but belongs to another song? [Edge Case, Spec §Clarifications]
  - The track names must be the same too; research D2 gives the reason.
- [x] CHK011 Is it said what happens to a listed session, with and without a click? [Coverage, Spec §FR-002, §Edge Cases]
  - FR-002 keeps it while nothing is pressed; the last edge case asks before it is replaced.
- [x] CHK012 Is it said that refusals of a plan and of an interrupted run make no offer? [Coverage, Spec §Clarifications]
  - Last answer: the plan itself is what the lock refuses.

## Non-Functional Requirements

- [x] CHK013 Are keyboard and spoken name defined for the button? [Accessibility, Spec §FR-006]
  - FR-006, with name, description and keys in the contract.
- [x] CHK014 Is the message free of a pointer to a button that is gone? [Clarity, Contract §Text]
  - The contract has a text for the changed song; found while judging this item that FR-005 did not ask for it. Added there.

## Dependencies & Assumptions

- [x] CHK015 Is the assumption about where a plan is kept written down? [Assumption, Spec §Assumptions]
  - First assumption: a song keeps no plan of its own.

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
