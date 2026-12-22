# Stopping Checklist: usage limits and other endings (MG-4047)

**Purpose**: Check that the requirements for ending a run safely are complete, clear and consistent
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)
**Ownership**: `[x]` means that the reviewer judged the requirement text as good enough. It says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Is the run's end defined for every kind of limit, the unknown kind included? [Completeness, Spec §FR-004, §FR-005] - FR-005 names pause or stop for all five kinds
- [x] CHK002 - Are the source page and its date named, and is a fixture required for each wording? [Completeness, Spec §FR-002] - FR-002 gives the page, 2026-12-22 and "each wording has a fixture"
- [x] CHK003 - Are an ended login, an overload and an error that nobody foresaw each given an end? [Completeness, Spec §FR-015, §FR-016] - FR-015 stop and pause; FR-016 for the rest
- [x] CHK004 - Is it said what a person must do to send the refused cell again, and where that is documented? [Completeness, Spec §FR-009, §FR-014] - FR-009 only a rerun; FR-014 the command reference

## Requirement Clarity

- [x] CHK005 - Is "the same unknown error" defined so that two readers would decide alike? [Clarity, Spec §FR-016] - FR-016, after review: separated by blanks, without case, words with a digit left out
- [x] CHK006 - Is "two cells in a row" defined for several cells at a time and for an interleave? [Clarity, Spec §FR-016, Edge Cases] - Edge Cases: the next one that ends; Story 5 scenario 4: from one run to the next
- [x] CHK007 - Is "pauses until its reset" free of the reading that the program itself waits? [Ambiguity, Spec §FR-007, Clarifications] - FR-007 says "hold every later start"; first clarification: it ends as paused, waiting is MG-3910
- [x] CHK008 - Is the bound for a believable reset time given as a number? [Clarity, Spec §FR-007] - FR-007: six hours after the attempt's end

## Requirement Consistency

- [x] CHK009 - Is the order of the two sources the same in the requirements, the edge cases and the plan? [Consistency, Spec §FR-001, Edge Cases] - FR-001 event first, edge case and plan summary the same; the exception for limits of one request was added to the edge case after review
- [x] CHK010 - Do the rules for a throttle and for the old wording "usage limit" not contradict each other? [Consistency, Spec §FR-011, §FR-012] - FR-011 excludes the throttle; FR-012 speaks of wordings that name no kind
- [x] CHK011 - Do the codes in the contract match the ends that the requirements give? [Consistency, Spec §FR-005, §FR-015] - contracts/limits.md compared row by row with FR-005, FR-011, FR-015, FR-016

## Scenario and Edge Case Coverage

- [x] CHK012 - Are requirements given for a limit's words inside a song, with a good end and with another error? [Coverage, Spec §FR-003] - Story 3 scenarios 1 and 2
- [x] CHK013 - Is it stated what happens to a finished song whose reply holds a rejected event? [Edge Case, Spec §Edge Cases] - fourth edge case: the song counts, the next reading finds the limit

## Safety and Privacy

- [x] CHK014 - Is a resend, a retry or a switch excluded for every new ending, not only for limits? [Coverage, Spec §FR-010] - FR-010 speaks of the whole feature; FR-015 refers to FR-009
- [x] CHK015 - Is it listed what the record may hold because of this feature, with everything else excluded? [Clarity, Spec §FR-013] - FR-013: kind, source, known words, model family, reset time, the hash

## Assumptions

- [x] CHK016 - Is it said that the page does not speak about runs without a terminal, and that no real example exists? [Assumption, Spec §Assumptions] - first assumption

## Notes

- `/speckit-implement` reads these marks and does not change them.
