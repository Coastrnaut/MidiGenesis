# Cost Booking Checklist: Cost limits count enough

**Purpose**: Test the wording of the requirements on booking, limits and estimates
**Created**: 2026-12-27
**Feature**: [spec.md](../spec.md)

**Note**: The boxes belong to the reviewer. `[x]` means the requirement is written well enough, not that the code is done.

## Requirement Completeness

- [ ] CHK001 Is a decision given for every way a request can end without usage, unknown statuses included? [Completeness, Spec §FR-002]
- [ ] CHK002 Are all limits and records named that must follow the shared decision, and those that stay as they are? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK003 Is it defined what happens to the answer itself when its usage counts as not given? [Completeness, Spec §FR-004]
- [ ] CHK004 Is it defined that tokens are booked with the worst case, not only money? [Completeness, Clarifications]

## Requirement Clarity

- [ ] CHK005 Are "worst case", "paid address" and "local server" defined before they are used? [Clarity, Spec §Background]
- [ ] CHK006 Is "usage given" defined by exact conditions on both counts? [Clarity, Spec §FR-004]
- [ ] CHK007 Is the lower bound for returned thinking written as a rule that gives one number? [Clarity, Spec §FR-007]
- [ ] CHK008 Is "an answer that had started" distinguishable from a refusal that calls itself the same? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK009 Do the table, the clarifications and the contract give the same decision for 408, 409, 422, 499, an unknown 4xx, a 400 from each kind of address and a rate limit with a status of 500 or above? [Consistency, Spec §FR-002]
- [ ] CHK010 Is the exception for a batch consistent with "whatever isn't known is the worst case"? [Consistency, Spec §FR-002, Assumptions]
- [ ] CHK011 Does "a local server stays free" agree with counting its unclear answers in the token limits? [Consistency, Spec §FR-006, Clarifications]
- [ ] CHK012 Do the requirements agree with rulings 452, 454 and 455? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK013 Does each functional requirement have a scenario or a success criterion that can fail? [Measurability, Spec §SC-001 to SC-010]
- [ ] CHK014 Is the reference that SC-004 compares with defined independently of the program's own estimate? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK015 Are a model without a price, a restart in the middle of a task and several earlier answers with thinking covered? [Coverage, Spec §Edge Cases]
- [ ] CHK016 Is it said what a person experiences when a limit stops a role task because of returned thinking? [Coverage, Spec §US3]
- [ ] CHK017 Is it excluded that the change sends, repeats or switches anything new? [Coverage, Spec §FR-011]

## Privacy, Words and Dependencies

- [ ] CHK018 Is it said that the new number is never sent, stored, shown or logged? [Privacy, Spec §FR-010]
- [ ] CHK019 Is it decided whether new words for the person are needed, and who approves them? [Completeness, Spec §FR-012]
- [ ] CHK020 Is each verdict traced to an official page, and is it said where the page is silent? [Assumption, research.md §R1]
- [ ] CHK021 Is the overlap with the branch of gate 10 and the order of work written down? [Dependency, plan.md §Order and overlap]

## Notes

- Boxes are ticked only from an outside reader's written report (TICK-RULE.md). The first report (`C:/GIT/MidiGenesis-tmp/closeout/judge-5240-spec.md`) read 2c36b6851b; the wording has changed since (ruling 457), so every box waits for the second reading.
