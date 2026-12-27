# Question Truth Checklist: "Change anyway" over a lock acts on the song as it is now

**Purpose**: Are the requirements complete and clear about what an answer does and what is said about it?
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the requirement text was judged good enough, not that the work is done.

## Requirement Completeness

- [x] CHK001 Is the result defined for both answers when the song changed, and when it did not? [Completeness, Spec §FR-001, §FR-002] Story 1, scenarios 1 to 3; the table in data-model.md has all pairs.
- [x] CHK002 Are versions, undo steps and the song shown all named as unchanged after a refusal? [Completeness, Spec §FR-002] Yes; the unsaved mark is added in contracts/answers.md.
- [x] CHK003 Is it stated which kinds of song are covered? [Completeness, Spec §SC-001] Classic song and song folder.

## Requirement Clarity

- [x] CHK004 Is "the song changed" defined so that two readers decide alike? [Clarity, Spec §FR-001, §FR-003] By content; storing an earlier edit does not count, and a change that is taken back does not either (Edge Cases).
- [x] CHK005 Is the reason in the refusal specified? [Clarity, Spec §FR-002] FR-002 gives the content, contracts/answers.md the words.
- [x] CHK006 Is it clear which changes may open the question? [Clarity, Spec §FR-005] Tempo, metre and key only.

## Requirement Consistency

- [x] CHK007 Do FR-004 and the refusal without a question (MG-3931) agree? [Consistency, Spec §FR-004] Story 2, scenario 1 states the refusal without a question.
- [x] CHK008 Does FR-005 agree with the rule that nothing may change while the region locks cannot be read? [Consistency, Spec §Clarifications] Third answer for an ordinary edit, FR-005 for tempo, metre and key: refused, never put as a question. (Opened again and corrected 2026-12-23; right in the second reading of rechecks/round3-boxes-n.md: FR-005, US3 scenario 2 and the contract say refused at once, no question; document.cpp:390 and :588, lock_check.cpp:327.)

## Scenario and Edge Case Coverage

- [x] CHK009 Is the case covered where the new song does not have the lock at all? [Coverage, Spec §Edge Cases] Refused all the same, with the reason why.
- [x] CHK010 Are other edits of the same moment covered? [Coverage, Spec §FR-004] Story 2, all three scenarios.
- [x] CHK011 Is the other program that changes the folder covered beside the finished composition? [Coverage, Spec §Story 1] Scenario 4 for a version that the studio shows, the last edge case for one that it does not show yet. (Opened again and corrected 2026-12-23; right in the second reading of rechecks/round3-boxes-n.md: the new edge case covers the version not shown yet; the edit waits and is taken back when the folder answers "stale".)

## Acceptance Criteria and Assumptions

- [x] CHK012 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-004] Songs, versions, edits, questions, planted faults.
- [x] CHK013 Is the assumption written down that the person cannot edit while the question is open? [Assumption, Spec §Assumptions] Yes.

## Notes

- Judged item by item on 2026-12-22 against spec, plan, data model and contract; no change of the spec was needed.
