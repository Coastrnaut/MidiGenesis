# Stopping Checklist: usage limits and other endings (MG-4047)

**Purpose**: Check that the requirements for ending a run safely are complete, clear and consistent
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)
**Ownership**: `[x]` means that the reviewer judged the requirement text as good enough. It says nothing about the code.

## Requirement Completeness

- [ ] CHK001 - Is the run's end defined for every kind of limit, the unknown kind included? [Completeness, Spec §FR-004, §FR-005]
- [ ] CHK002 - Are the source page and its date named, and is a fixture required for each wording? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are an ended login, an overload and an error that nobody foresaw each given an end? [Completeness, Spec §FR-015, §FR-016]
- [ ] CHK004 - Is it said what a person must do to send the refused cell again, and where that is documented? [Completeness, Spec §FR-009, §FR-014]

## Requirement Clarity

- [ ] CHK005 - Is "the same unknown error" defined so that two readers would decide alike? [Clarity, Spec §FR-016]
- [ ] CHK006 - Is "two cells in a row" defined for several cells at a time and for an interleave? [Clarity, Spec §FR-016, Edge Cases]
- [ ] CHK007 - Is "pauses until its reset" free of the reading that the program itself waits? [Ambiguity, Spec §FR-007, Clarifications]
- [ ] CHK008 - Is the bound for a believable reset time given as a number? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK009 - Is the order of the two sources the same in the requirements, the edge cases and the plan? [Consistency, Spec §FR-001, Edge Cases]
- [ ] CHK010 - Do the rules for a throttle and for the old wording "usage limit" not contradict each other? [Consistency, Spec §FR-011, §FR-012]
- [ ] CHK011 - Do the codes in the contract match the ends that the requirements give? [Consistency, Spec §FR-005, §FR-015]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are requirements given for a limit's words inside a song, with a good end and with another error? [Coverage, Spec §FR-003]
- [ ] CHK013 - Is it stated what happens to a finished song whose reply holds a rejected event? [Edge Case, Spec §Edge Cases]

## Safety and Privacy

- [ ] CHK014 - Is a resend, a retry or a switch excluded for every new ending, not only for limits? [Coverage, Spec §FR-010]
- [ ] CHK015 - Is it listed what the record may hold because of this feature, with everything else excluded? [Clarity, Spec §FR-013]

## Assumptions

- [ ] CHK016 - Is it said that the page does not speak about runs without a terminal, and that no real example exists? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these marks and does not change them.
