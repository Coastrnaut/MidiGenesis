# Plan Offer Checklist: A refused brief session offers the plan of the open song

**Purpose**: Requirements quality of the offer: what counts as the plan, no action without a choice, its end, texts, keyboard
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the requirement is well written. It says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is it defined which text is the plan of the open song? [Completeness, Spec §Clarifications]
- [ ] CHK002 Are all texts of the offer and of its end written down? [Completeness, Contract §Text]
- [ ] CHK003 Is it stated which settings the started session uses, and which of the brief are left out? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK004 Is "without a choice" made countable? [Clarity, Spec §SC-002]
- [ ] CHK005 Is the length of the shown title defined, and the case without a title? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK006 Does the text without an offer agree with MG-3947 word for word? [Consistency, Spec §FR-004]
- [ ] CHK007 Do the ends of the offer agree between the clarification, FR-005, the data model and the contract? [Consistency, Spec §FR-005]
- [ ] CHK008 Is it consistent that the button asks for consent while the offer asks nothing? [Consistency, Spec §FR-002, §FR-003]

## Scenario and Edge Case Coverage

- [ ] CHK009 Are all cases without a usable plan listed? [Coverage, Spec §SC-003]
- [ ] CHK010 Is a plan defined that fits the song by its locks but belongs to another song? [Edge Case, Spec §Clarifications]
- [ ] CHK011 Is it said what happens to a listed session, with and without a click? [Coverage, Spec §FR-002, §Edge Cases]
- [ ] CHK012 Is it said that refusals of a plan and of an interrupted run make no offer? [Coverage, Spec §Clarifications]

## Non-Functional Requirements

- [ ] CHK013 Are keyboard and spoken name defined for the button? [Accessibility, Spec §FR-006]
- [ ] CHK014 Is the message free of a pointer to a button that is gone? [Clarity, Contract §Text]

## Dependencies & Assumptions

- [ ] CHK015 Is the assumption about where a plan is kept written down? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
