# View Refusal Requirements Checklist: MG-1620

**Purpose**: Unit tests for the requirements on the view limits, the message, the kept view and the saved song
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are both view limits (saved text size and hidden-track count) stated with numbers? [Completeness, Spec §FR-001] (met: FR-001: 4096 bytes, 256 hidden tracks)
- [x] CHK002 Is the message content defined (names the view, says the song is not affected)? [Completeness, Spec §FR-001] (met: FR-001 and Clarifications (existing message text))
- [x] CHK003 Are the song kinds covered named, with the path each takes? [Completeness, Assumption] (met: Assumptions: workspace songs via the service, untitled and classic songs via studio settings)

## Requirement Clarity

- [x] CHK004 Is "the song is still saved" defined as a countable outcome? [Clarity, Spec §SC-002] (met: SC-002: exactly 2 versions gained)
- [x] CHK005 Is the limit boundary (inclusive or exclusive) stated? [Clarity, Edge Case] (met: Edge Cases: 4096 bytes kept (inclusive))

## Requirement Consistency

- [x] CHK006 Do FR-004 and the Clarifications agree on when the message is shown (once per oversized view)? [Consistency, Spec §FR-004] (met: FR-004 fixed in review to say once per oversized view, matching Clarifications)
- [x] CHK007 Is refusing whole (no trimming) consistent across the spec and the plan? [Consistency] (met: Clarifications (refused whole) and research.md decision 1)

## Scenario and Edge Coverage

- [x] CHK008 Is the read-only song case defined? [Coverage, Edge Case] (met: Edge Cases: read-only writes nothing, no message)
- [x] CHK009 Is the earlier view's fate after a refusal defined? [Coverage, Spec §FR-002] (met: FR-002 and Acceptance Scenario 4: the earlier view stays)

## Dependencies and Constraints

- [x] CHK010 Are the GUI part as a studio window split, offline, no spend and no metric rows stated? [Assumption] (open again 2026-12-26 for the outside reader's second look: the Assumptions now say the studio message is a change in the studio window, not a split, as the closeout read of 2026-12-26 asked; was: met: Assumptions: studio window split; offline, no spend, no metric rows) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": spec.md:77-78)

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
