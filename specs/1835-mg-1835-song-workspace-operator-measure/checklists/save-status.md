# Save Status Requirements Quality Checklist: MG-1835

**Purpose**: Unit tests for the requirements of the confirmed save time
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Clarity

- [x] CHK001 - Are "confirmed time" and "delay" defined with their start and end points? [Clarity, Spec §FR-001, Clarifications] — Met: FR-001 and Clarifications Q2 (oldest edit of the stored batch to confirmation).
- [x] CHK002 - Is "during audition" defined so a test can set it up? [Clarity, Spec §Clarifications] — Met: Clarifications Q3 (audition playing for the whole sequence; once also with nothing playing).
- [x] CHK003 - Is the clock source stated? [Clarity, Spec §FR-001, Assumptions] — Met: FR-001 (caller's clock) and Assumptions (simulated in tests).

## Honesty and Coverage

- [x] CHK004 - Are the unconfirmed cases (failed, refused, in flight) each stated? [Coverage, Spec §FR-003, Story 2] — Met: FR-003 and Story 2 scenarios 1-3 (failed, in flight, refused; refused scenario added in this review).
- [x] CHK005 - Is the read-back confirmation case stated with its source mark? [Coverage, Spec §FR-004] — Met: FR-004 and Story 2 scenario 4 (read-back time and source mark).
- [x] CHK006 - Is the behaviour while newer edits are pending stated? [Edge Case, Spec §FR-007] — Met: FR-007 and Clarifications Q1 (kept while pending; FR-007 moved after FR-006 in this review).
- [x] CHK007 - Are both store paths (immediate and writer thread) covered? [Coverage, Spec §Edge Cases] — Met: Edge Cases (synchronous and writer-thread paths).

## Compatibility

- [x] CHK008 - Is the old route without a clock stated? [Consistency, Spec §FR-005] — Met: FR-005 and Edge Cases (no clock: unchanged).
- [x] CHK009 - Is it stated that stored songs and the badge text are unchanged, and which song kinds are covered? [Consistency, Spec §FR-006, Input] — Met: FR-006 (in memory, badge text) and Input (workspace songs; classic .mgproj not covered).

## Acceptance

- [x] CHK010 - Are SC-001..SC-004 exact and checkable on a simulated clock? [Measurability, Spec §Success Criteria] — Met: SC-001..SC-004 (exact ms values, identical snapshot, 3 of 3 cases, existing checks).

## Added 2026-12-31 for User Story 3 (open for the reader)

- [x] CHK011 - Is it stated which branch the shown time belongs to, and what a switch of branch does? [Clarity, Spec §FR-008, Scenario 6, Clarifications 2026-12-31]
- [x] CHK012 - Is it stated when neither sentence is shown, and why? [Completeness, Spec §FR-008, Scenarios 5 and 6]
- [x] CHK013 - Is it listed what counts as a save of this window, an album run included, and for which branch? [Completeness, Spec §FR-010, Scenarios 4 and 7]
- [x] CHK014 - Is it stated that a failed, refused or running save and another program's version don't move the time? [Coverage, Spec §FR-009, §FR-011, Scenarios 3 and 8]
- [x] CHK015 - Are both places (tooltip and screen-reader description), the words, the local time and the unchanged label text stated? [Clarity, Spec §FR-006, §FR-008, Clarifications 2026-12-31]
- [x] CHK016 - Is SC-005 countable, scenario by scenario? [Measurability, Spec §SC-005]

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
