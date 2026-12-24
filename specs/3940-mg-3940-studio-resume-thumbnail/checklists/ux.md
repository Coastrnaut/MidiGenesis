# UX and safety checklist: MG-3940

**Purpose**: requirements quality for the resume choice
**Created**: 2026-12-22

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

- [x] CHK001 Is "resumable item" defined by an exact list of states? [Clarity, Spec §FR-002] — met: FR-002 lists the five states and the excluded ones (reader ae11, 2026-12-23: right)
- [x] CHK002 Are the size-class thresholds and thumbnail sizes stated as numbers? [Measurability, Spec §FR-005] — met: FR-005 and SC-002 (reader ae11, 2026-12-23: right)
- [x] CHK003 Is the behaviour with no screen information stated? [Edge Case, Spec §Edge Cases, §FR-005] — met: Edge Cases and FR-005 (regular class, "not known") (reader ae11, 2026-12-23: right)
- [x] CHK004 Is it stated that marks differ by more than colour? [Accessibility, Spec §FR-004] — met: FR-004 (shape and text) (reader ae11, 2026-12-23: right)
- [x] CHK005 Is the legend required to hold exactly the drawn marks, no more, no fewer? [Clarity, Spec §FR-006] — met: FR-006 and SC-003 (reader ae11, 2026-12-23: right)
- [x] CHK006 Is the no-resend rule for uncertain tasks stated with a test? [Safety, Spec §FR-007, §SC-004] — met: FR-007, US4 scenario 1, SC-004 (reader ae11, 2026-12-23: right)
- [x] CHK007 Is Not now required to change nothing, with a test? [Safety, Spec §FR-008, §US4] — met: FR-008, US4 scenario 2, SC-004 (reader ae11, 2026-12-23: right)
- [x] CHK008 Is the default button and keyboard reachability stated? [Accessibility, Spec §FR-009] — met: FR-009 (Not now default, keyboard) (reader ae11, 2026-12-23: right)
- [x] CHK009 Is the empty case (nothing to resume) stated with its message? [Edge Case, Spec §FR-001, §US1-3] — met: FR-001 and US1 scenario 3; the text is in the contract (reader ae11, 2026-12-23: right)
- [x] CHK010 Is "runs started" defined so the test can count it? [Clarity, Spec §Clarifications] — met: Clarifications (history entries into running) (reader ae11, 2026-12-23: right)
- [x] CHK011 Are out-of-scope resume paths (composer run resume) named? [Scope, Spec §Assumptions] — met: Assumptions (composer run resume out of scope) (reader ae11, 2026-12-23: right)
- [x] CHK012 Is the source of the screen size (which screen, when read) stated? [Clarity, Spec §FR-005] — met: FR-005 and Clarifications (window centre, read once) (reader ae11, 2026-12-23: right)
- [x] CHK013 Is a time target stated for opening the choice with many tasks? [Non-Functional, Gap] — not met at first: only the plan had 200 ms; fixed, SC-005 added (reader ae11, 2026-12-23: right)
- [x] CHK014 Are the mark names in the spec consistent with the legend texts in the contract? [Consistency, Spec §FR-004, contracts/resume-choice.md] — not met at first: the contract said "waiting"; fixed to "waiting for approval" (reader ae11, 2026-12-23: right)
- [x] CHK015 Is the behaviour stated when there are more thumbnails than fit? [Edge Case, Spec §Edge Cases] — met: Edge Cases (scrolls, count shown) (reader ae11, 2026-12-23: right)
- [x] CHK016 Is it stated what a bar without a list of resumable items does, without conflicting with FR-001? [Conflict, Spec §FR-001, plan Design 6] — not met at first: the plan kept the old path without the list, FR-001 did not say so; fixed in Assumptions (reader ae11, 2026-12-23: right)
- [x] CHK017 Is the handling of task names too long for a thumbnail stated? [Edge Case, Spec §Edge Cases] — met: Edge Cases (ellipsis, tooltip, accessible name) (reader ae11, 2026-12-23: right)


## Notes

- Reviewed 2026-12-22 by the feature agent; 17/17 met after the fixes noted.
