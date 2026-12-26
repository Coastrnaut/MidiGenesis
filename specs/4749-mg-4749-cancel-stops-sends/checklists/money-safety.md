# Money Safety Checklist: Cancel, Pause and Save & close stop the run that is sending

**Purpose**: Check that the requirements about stopping paid requests are complete, clear and consistent
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: The reviewer owns these boxes. `[x]` means that the requirement text is good enough, not that code exists.

## Requirement Completeness

- [x] CHK001 Are all kinds of request that must ask first listed (role, tool turn, repair, repeat after a rate limit)? [Completeness, Spec §FR-002]
- [x] CHK002 Is the outcome defined for every stored status, including unreadable and not found? [Completeness, Spec §FR-002]
- [x] CHK003 Is it defined what happens to a request under way, separately for Cancel, Pause and Save & close? [Completeness, Spec §FR-003, §FR-004, §US2]
- [x] CHK004 Are requirements defined for a run that has no saved session? [Completeness, Spec §US3]
- [x] CHK005 Is the behaviour defined when the stop itself cannot be stored? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK006 Is "nothing more will be sent" clear enough to decide when "Run cancelled." may appear? [Clarity, Spec §FR-006]
- [x] CHK007 Is the difference between "Pausing" and "Paused" defined by a condition a person can observe? [Clarity, Spec §US2]
- [x] CHK008 Is "names the run" specific about what identifies it? [Ambiguity, Spec §FR-007]

## Requirement Consistency

- [x] CHK009 Are the Session tab's Cancel and Run controls' Cancel run distinguished without a conflict about resuming? [Consistency, Spec §Assumptions, §FR-010]
- [x] CHK010 Do the pause rule for the store (wait) and the resume rule (lift the pause first) agree? [Consistency, Spec §FR-002, §FR-010]
- [x] CHK011 Is the boundary with MG-4486 free of overlap and gaps? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK012 Can every success criterion be measured by counting requests or offers? [Measurability, Spec §SC-001..SC-005]
- [x] CHK013 Is it stated which faults the tests must detect? [Measurability, Spec §SC-006]

## Scenario and Edge Case Coverage

- [x] CHK014 Are cancel while paused, cancel twice, and closing while paused addressed? [Coverage, Spec §Edge Cases]
- [x] CHK015 Is recovery after the program ends during a pause specified, without a second charge? [Coverage, Spec §US2, §FR-012]
- [ ] CHK016 Is opening another song during a run addressed? [Coverage, Spec §Edge Cases]
- [x] CHK017 Are a tab built before the run and a tab showing another session both addressed? [Coverage, Spec §US3]

## Privacy, Dependencies and Assumptions

- [x] CHK018 Are "no resend", "no other provider" and "no new outbound data" stated? [Completeness, Spec §FR-014]
- [x] CHK019 Are the paid senders outside this feature named, with who reports them? [Assumption, Spec §FR-013, §Assumptions]

## Notes

- Judged by research on 2026-12-25 (report J4749): CHK002, 005, 006, 007, 009, 011, 012, 014, 017 and 018 are met. Report J4749b of
  the same day: CHK001, 003, 004, 008, 010, 013, 015 and 019 are met too. CHK016 waits for research to read the text about leaving a song.
- `/speckit-implement` reads these boxes and does not change them.
